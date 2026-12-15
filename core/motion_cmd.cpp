#include "motion_cmd.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "motion_queue.h"
#include "planner.h"  // Step 5.11
#include "motion_limits.h"
#include "soft_limits.h"
#include "extruder.h"
#include "stepper_out.h"
#include "axis_move.h"
#include "hal_step_timer.h"
#include "error.h"
#include "endstop_guard.h"   // Step 6.2
#include "step_gen.h"        // Step 6.2
#include "print_state.h"     // Step 9.4
#include "zcomp.h"           // Step 14
#include "bed_mesh.h"        // Step 14
#include "kinematics.h"      // Step 15.1
#include <math.h>
#include <stdlib.h>

// Debug variables; visible in CubeIDE via Live Expressions. Numbers are permanent.
extern "C" {
volatile uint32_t mc_dbg_164_gm_result   = 0;  // Read-only: last G0/G1 result (0 none, 1 accepted, 2 invalid parameter, 3 soft limit, 4 kill or not armed, 5 cold extrusion, 6 entry error, 7 move too large, 8 endstop hit (step 6.2), 9 kinematics refused (step 15.1))
volatile uint32_t mc_dbg_165_gm_accepted = 0;  // Read-only: accepted G0/G1 count
volatile uint32_t mc_dbg_166_gm_refused  = 0;  // Read-only: refused G0/G1 count
volatile uint32_t mc_dbg_167_gm_segments = 0;  // Read-only: total blocks pushed to queue
volatile uint32_t mc_dbg_168_gm_clamped  = 0;  // Read-only: count of moves speed/accel clamped
volatile int32_t  mc_dbg_169_gm_pos_x_um = 0;  // Read-only: logical X position in micrometers
volatile int32_t  mc_dbg_170_gm_pos_y_um = 0;  // Y
volatile int32_t  mc_dbg_171_gm_pos_z_um = 0;  // Z
volatile int32_t  mc_dbg_172_gm_pos_e_um = 0;  // E
volatile uint32_t mc_dbg_182_mt_en_mask  = 0;  // Read-only: enabled drivers (bit 0 = X ... bit 3 = E)
volatile uint32_t mc_dbg_183_mt_refused  = 0;  // Read-only: refused M17/M18/M84 count
volatile uint32_t mc_dbg_188_motion_busy = 0;   // Read-only: 1 = mc_motion_busy() is currently true (real or fake motion), 0 = idle (step 5.12)
volatile uint32_t mc_dbg_501_speed_factor_pct = MC_SPEED_FACTOR_DEFAULT_PCT; // Read-only: current M220 speed factor, percent (step 11.3)
volatile uint32_t mc_dbg_502_flow_factor_pct  = MC_FLOW_FACTOR_DEFAULT_PCT;  // Read-only: current M221 flow factor, percent (step 11.3)
extern volatile uint32_t mc_dbg_80_mv_arm;
extern volatile uint32_t mc_dbg_112_mq_run;
extern volatile uint32_t mc_dbg_602_ml_seg_cnt;
volatile int32_t mc_dbg_630_ml_mid_corr_um = 0;  // Read-only: Z compensation at end of middle segment of last split move (micrometers)
}

namespace mc {
namespace {

struct MoveStateCtx {
    int32_t  total_delta[4];
    uint32_t max_delta;
    uint32_t num_blocks;
    uint32_t current_block_k;
    float    start_pos[4];
    float    target_pos[4];
    float    spmm[4];
    int32_t  queued_steps[4];
    uint32_t start_hz;
    uint32_t cruise_hz;
    uint32_t accel_sps2;
    uint8_t  dir_mask;
    float    comp_target;
    bool     mesh_split;   // This move is split due to mesh
    int32_t  z_prev_abs;   // Absolute Z steps at end of previous segment
    int32_t  bs_steps;     // Baby step count for this move
    float    comp_start;   // Compensation at move start
    float    last_frac;    // Traveled fraction up to last queued segment
    float    last_comp;    // Compensation of last queued segment
    uint32_t hit_seq;   // Step 6.2: endstop hit count at start of this command
};

MoveStateCtx g_move = {};

void record_refuse(uint32_t result_code) {
    mc_dbg_164_gm_result = result_code;
    mc_dbg_166_gm_refused += 1U;
}

int32_t to_um(float mm) {
    return lroundf(mm * 1000.0f);
}

// When move is interrupted mid-execution, restores logical position based on queued steps
void restore_partial_position() {
    for (uint8_t i = 0U; i < 4U; ++i) {
        const float added_mm = static_cast<float>(g_move.queued_steps[i]) / g_move.spmm[i];
        mc_position_set(i, g_move.start_pos[i] + added_mm);
    }
    if (g_move.mesh_split) {
        // Logical Z should not include mesh compensation
        mc_position_set(2U, g_move.start_pos[2] + ((g_move.target_pos[2] - g_move.start_pos[2]) * g_move.last_frac));
        mc_zcomp_commit(g_move.last_comp);
    }
}

}  // namespace

uint32_t mc_motion_speed_factor_get() {
    return mc_dbg_501_speed_factor_pct;
}

bool mc_motion_speed_factor_set(uint32_t pct) {
    if ((pct < MC_SPEED_FACTOR_MIN_PCT) || (pct > MC_SPEED_FACTOR_MAX_PCT)) { return false; }
    mc_dbg_501_speed_factor_pct = pct;
    return true;
}

uint32_t mc_motion_flow_factor_get() {
    return mc_dbg_502_flow_factor_pct;
}

bool mc_motion_flow_factor_set(uint32_t pct) {
    if ((pct < MC_FLOW_FACTOR_MIN_PCT) || (pct > MC_FLOW_FACTOR_MAX_PCT)) { return false; }
    mc_dbg_502_flow_factor_pct = pct;
    return true;
}

void mc_gmove_init() {
    g_move = MoveStateCtx{};
    mc_dbg_630_ml_mid_corr_um = 0;
    mc_dbg_164_gm_result   = 0U;
    mc_dbg_165_gm_accepted = 0U;
    mc_dbg_166_gm_refused  = 0U;
    mc_dbg_167_gm_segments = 0U;
    mc_dbg_168_gm_clamped  = 0U;
    mc_dbg_182_mt_en_mask  = 0U;
    mc_dbg_183_mt_refused  = 0U;
    mc_dbg_501_speed_factor_pct = MC_SPEED_FACTOR_DEFAULT_PCT;
    mc_dbg_502_flow_factor_pct  = MC_FLOW_FACTOR_DEFAULT_PCT;
}

void mc_gmove_poll() {
    mc_dbg_169_gm_pos_x_um = to_um(mc_position_get(0U));
    mc_dbg_170_gm_pos_y_um = to_um(mc_position_get(1U));
    mc_dbg_171_gm_pos_z_um = to_um(mc_position_get(2U));
    mc_dbg_172_gm_pos_e_um = to_um(mc_position_get(3U));

    uint32_t mask = 0U;
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (mc_stepper_is_enabled(static_cast<StepAxis>(i))) {
            mask |= (1U << i);
        }
    }
    mc_dbg_182_mt_en_mask = mask;
    mc_dbg_188_motion_busy = mc_motion_busy() ? 1U : 0U;
}

void mc_gmove_note_mt_refused() {
    mc_dbg_183_mt_refused += 1U;
}

GcodeStatus mc_gmove_run(const GcodeCommand& cmd, bool first_call) {
    if (first_call) {
        // Step 6.2: if new endstop stop is not processed yet, process it now to keep logical position accurate
        mc_eguard_poll();
        // When queue is empty logical position and real steps match; store their offset
        if (!mc_mq_busy()) {
            mc_eguard_snapshot();
        }

        // a) F parameter (initial validation; feedrate only applied if command is accepted - step 5.11)
        const bool has_f = mc_gcode_has(cmd, 'F');
        float f_pending = 0.0f;
        if (has_f) {
            if (!mc_gcode_has_value(cmd, 'F')) {
                record_refuse(2U);
                return GcodeStatus::Error;
            }
            f_pending = mc_gcode_value(cmd, 'F', 0.0f);
            if (isnan(f_pending) || !((f_pending >= kModeMinFeedMmMin) && (f_pending <= kModeMaxFeedMmMin))) {
                record_refuse(2U);
                return GcodeStatus::Error;
            }
        }

        // b) X, Y, Z, E parameters check
        static const char kLetters[4] = { 'X', 'Y', 'Z', 'E' };
        float raw_val[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        bool  has_axis[4] = { false, false, false, false };

        for (uint8_t i = 0U; i < 4U; ++i) {
            has_axis[i] = mc_gcode_has(cmd, kLetters[i]);
            if (has_axis[i]) {
                if (!mc_gcode_has_value(cmd, kLetters[i])) {
                    record_refuse(2U);
                    return GcodeStatus::Error;
                }
                raw_val[i] = mc_gcode_value(cmd, kLetters[i], 0.0f);
                if (isnan(raw_val[i]) || (fabsf(raw_val[i]) > kModeMaxPositionMm)) {
                    record_refuse(2U);
                    return GcodeStatus::Error;
                }
            }
        }

        // c) Target position calculation
        float current_pos[4];
        float target_pos[4];
        const bool rel_xyz = mc_mode_relative_get();
        const bool rel_e   = mc_mode_e_relative_get();

        for (uint8_t i = 0U; i < 4U; ++i) {
            current_pos[i] = mc_position_get(i);
            if (has_axis[i]) {
                const bool is_rel = (i == 3U) ? rel_e : rel_xyz;
                target_pos[i] = is_rel ? (current_pos[i] + raw_val[i]) : raw_val[i];
            } else {
                target_pos[i] = current_pos[i];
            }
        }

        // d) Safety condition
        if (mc_is_killed() || (mc_dbg_80_mv_arm != 1U)) {
            record_refuse(4U);
            return GcodeStatus::Error;
        }

        // e) Soft limits check (step 10.6)
        for (uint8_t i = 0U; i < 3U; ++i) {
            if (!mc_softlimit_allows(i, target_pos[i])) {
                mc_softlimit_note_homed_refused(i);
                mc_softlimit_note_refused();
                record_refuse(3U);
                return GcodeStatus::Error;
            }
        }

        // f) Delta steps and dir mask
        int32_t delta[4];
        float   spmm[4];
        uint8_t dir_mask = 0U;
        uint32_t max_delta = 0U;
        bool any_steps = false;

        // Apply pending baby steps (step 14.5): applied value updated first so target compensation includes it
        int32_t bs_steps = 0;
        const int32_t bs_pending = mc_zcomp_baby_pending_steps();
        if (bs_pending != 0) {
            int32_t bs_apply = bs_pending;
            const int32_t max_bs = static_cast<int32_t>(MC_BABY_MAX_STEPS_PER_MOVE);
            if (bs_apply > max_bs)  { bs_apply = max_bs; }
            if (bs_apply < -max_bs) { bs_apply = -max_bs; }
            mc_zcomp_baby_consume_steps(bs_apply);
            bs_steps = bs_apply;
        }

        const float comp_start  = mc_zcomp_applied();
        const float comp_target = mc_zcomp_target(target_pos[0], target_pos[1], target_pos[2]);
        g_move.comp_target = comp_target;

        // Step 15.1: Cartesian position (with Z compensation) to motor position through the kinematics layer
        const Mechanism kin = mc_kin_active();
        const float cart_target[3] = { target_pos[0], target_pos[1], target_pos[2] + comp_target };
        const float cart_start[3]  = { current_pos[0], current_pos[1], current_pos[2] + comp_start };
        float motor_target[3];
        float motor_start[3];
        if (!mc_kin_inverse(kin, cart_target, motor_target) || !mc_kin_inverse(kin, cart_start, motor_start)) {
            record_refuse(9U);
            return GcodeStatus::Error;
        }

        for (uint8_t i = 0U; i < 4U; ++i) {
            spmm[i] = mc_mode_spmm_get(i);
            int32_t target_s, pos_s;
            if (i < 3U) {
                target_s = lroundf(motor_target[i] * spmm[i]);
                pos_s    = lroundf(motor_start[i] * spmm[i]);
            } else {
                target_s = lroundf(target_pos[i] * spmm[i]);
                pos_s    = lroundf(current_pos[i] * spmm[i]);
            }
            delta[i] = target_s - pos_s;

            if (labs(delta[i]) > 100000000L) {
                record_refuse(7U);
                return GcodeStatus::Error;
            }
        }

        // Step 11.3: Apply M221 flow factor to E step changes
        if (delta[3] != 0) {
            const uint32_t flow_pct = mc_dbg_502_flow_factor_pct;
            if (flow_pct != 100U) {
                const float scaled_d = static_cast<float>(delta[3]) * (static_cast<float>(flow_pct) / 100.0f);
                delta[3] = lroundf(scaled_d);
            }
        }

        for (uint8_t i = 0U; i < 4U; ++i) {
            if (delta[i] != 0) {
                any_steps = true;
                if (delta[i] > 0) {
                    dir_mask |= static_cast<uint8_t>(1U << i);
                }
                const uint32_t abs_d = static_cast<uint32_t>(labs(delta[i]));
                if (abs_d > max_delta) {
                    max_delta = abs_d;
                }
            }
        }

        // g) If all delta == 0
        if (!any_steps) {
            for (uint8_t i = 0U; i < 4U; ++i) {
                mc_position_set(i, target_pos[i]);
            }
            if (has_f) {
                (void)mc_mode_feed_set(f_pending);  // Feedrate applied only if command is accepted (step 5.11)
            }
            mc_dbg_164_gm_result   = 1U;
            mc_dbg_165_gm_accepted += 1U;
            return GcodeStatus::Done;
        }

        // h) Cold extrusion check
        if ((delta[3] != 0) && !mc_extruder_allowed()) {
            mc_extruder_note_refused();
            record_refuse(5U);
            return GcodeStatus::Error;
        }

        // i) Speed and Acceleration calculations
        const bool has_xyz = (delta[0] != 0) || (delta[1] != 0) || (delta[2] != 0);
        float len_mm = 0.0f;

        if (has_xyz) {
            // Step 15.3: length of the Cartesian displacement produced by the rounded motor steps.
            // For the Cartesian mechanism this is identical to the old motor-length formula.
            float motor_mm[3];
            for (uint8_t i = 0U; i < 3U; ++i) {
                motor_mm[i] = static_cast<float>(delta[i]) / spmm[i];
            }
            float cart_mm[3];
            float len2 = 0.0f;
            if (mc_kin_forward(kin, motor_mm, cart_mm)) {
                for (uint8_t i = 0U; i < 3U; ++i) {
                    len2 += cart_mm[i] * cart_mm[i];
                }
            } else {
                record_refuse(9U);
                return GcodeStatus::Error;
            }
            len_mm = sqrtf(len2);
            if (!(len_mm > 0.0f)) {
                record_refuse(9U);
                return GcodeStatus::Error;
            }
        } else {
            len_mm = static_cast<float>(labs(delta[3])) / spmm[3];
        }

        uint8_t master = 0U;
        for (uint8_t i = 1U; i < 4U; ++i) {
            if (labs(delta[i]) > labs(delta[master])) {
                master = i;
            }
        }

        const float hz_per_mms = static_cast<float>(labs(delta[master])) / len_mm;
        float v_mms = has_f ? (f_pending / 60.0f) : mc_mode_feed_get_mms();  // Feedrate applied only if command is accepted (step 5.11)

        // Step 11.3: Apply M220 speed factor before limiting with max speed of each axis
        const uint32_t speed_pct = mc_dbg_501_speed_factor_pct;
        if (speed_pct != 100U) {
            v_mms = v_mms * (static_cast<float>(speed_pct) / 100.0f);
        }

        bool clamped = false;

        if (has_xyz) {
            for (uint8_t i = 0U; i < 4U; ++i) {
                if (delta[i] != 0) {
                    const float axis_mm = static_cast<float>(labs(delta[i])) / spmm[i];
                    const float max_axis_v = mc_mlim_feed_get(i);
                    const float max_v = max_axis_v * (len_mm / axis_mm);
                    if (v_mms > max_v) {
                        v_mms = max_v;
                        clamped = true;
                    }
                }
            }
        } else {
            const float max_e_v = mc_mlim_feed_get(3U);
            if (v_mms > max_e_v) {
                v_mms = max_e_v;
                clamped = true;
            }
        }

        uint32_t cruise_hz = static_cast<uint32_t>(lroundf(v_mms * hz_per_mms));
        if (cruise_hz > kAxisMoveMaxRateHz) {
            cruise_hz = kAxisMoveMaxRateHz;
            clamped = true;
        }
        if (cruise_hz < 1U) {
            cruise_hz = 1U;
        }

        const float min_feed = mc_mlim_minfeed_get();
        uint32_t start_hz = static_cast<uint32_t>(lroundf(min_feed * hz_per_mms));
        if (start_hz < kStepTimerMinHz) {
            start_hz = kStepTimerMinHz;
        }
        if (start_hz > cruise_hz) {
            start_hz = cruise_hz;
        }

        uint8_t kind = 2U;
        if (!has_xyz && (delta[3] != 0)) {
            kind = 1U;
        } else if (has_xyz && (delta[3] > 0)) {
            kind = 0U;
        }

        const float acc_mms2 = mc_mlim_acc_get(kind);
        uint32_t accel_sps2 = static_cast<uint32_t>(lroundf(acc_mms2 * hz_per_mms));
        if (accel_sps2 < kAxisAccelMinSps2) {
            accel_sps2 = kAxisAccelMinSps2;
            clamped = true;
        } else if (accel_sps2 > kAxisAccelMaxSps2) {
            accel_sps2 = kAxisAccelMaxSps2;
            clamped = true;
        }

        if (clamped) {
            mc_dbg_168_gm_clamped += 1U;
        }

        if (has_f) {
            (void)mc_mode_feed_set(f_pending);  // Feedrate applied only if command is accepted (step 5.11)
        }

        // Segmenting into blocks
        uint32_t num_blocks = (max_delta + kAxisMoveMaxSteps - 1U) / kAxisMoveMaxSteps;

        const float move_dx   = target_pos[0] - current_pos[0];
        const float move_dy   = target_pos[1] - current_pos[1];
        const float xy_len_mm = sqrtf((move_dx * move_dx) + (move_dy * move_dy));
        const bool  mesh_split = mc_mesh_enabled_get()
                                 && ((delta[0] != 0) || (delta[1] != 0))
                                 && (xy_len_mm > MC_MESH_SEG_MM);
        if (mesh_split) {
            const uint32_t n_seg = static_cast<uint32_t>(ceilf(xy_len_mm / MC_MESH_SEG_MM));
            if (n_seg > num_blocks) {
                num_blocks = n_seg;
            }
        }

        g_move.max_delta       = max_delta;
        g_move.num_blocks      = num_blocks;
        g_move.current_block_k = 0U;
        g_move.start_hz        = start_hz;
        g_move.cruise_hz       = cruise_hz;
        g_move.accel_sps2      = accel_sps2;
        g_move.dir_mask        = dir_mask;
        g_move.mesh_split = mesh_split;
        g_move.bs_steps   = bs_steps;
        g_move.comp_start = comp_start;
        g_move.last_comp  = comp_start;
        g_move.last_frac  = 0.0f;
        g_move.z_prev_abs = static_cast<int32_t>(lroundf((current_pos[2] + comp_start) * spmm[2]));

        for (uint8_t i = 0U; i < 4U; ++i) {
            g_move.total_delta[i]  = delta[i];
            g_move.start_pos[i]    = current_pos[i];
            g_move.target_pos[i]   = target_pos[i];
            g_move.spmm[i]         = spmm[i];
            g_move.queued_steps[i] = 0;
        }
        g_move.hit_seq = mc_stepgen_endstop_hits();
    }

    // Step 6.2: if endstop stopped after start of this command, do not queue remaining blocks
    if (mc_stepgen_endstop_hits() != g_move.hit_seq) {
        g_move.current_block_k = g_move.num_blocks;
        record_refuse(8U);
        return GcodeStatus::Error;
    }

    // Phase 2: Pushing blocks to queue
    while ((g_move.current_block_k < g_move.num_blocks) && (mc_plan_count() < (kPlanQueueSize - 1U))) {
        // Step 6.2: if endstop stopped after start of this command, do not queue remaining blocks
        if (mc_stepgen_endstop_hits() != g_move.hit_seq) {
            g_move.current_block_k = g_move.num_blocks;
            record_refuse(8U);
            return GcodeStatus::Error;
        }

        if (mc_is_killed() || (mc_dbg_80_mv_arm != 1U)) {
            restore_partial_position();
            record_refuse(6U);
            return GcodeStatus::Error;
        }

        const uint32_t k = g_move.current_block_k;
        const uint32_t n = g_move.num_blocks;
        MotionBlock b = {};
        b.start_hz   = g_move.start_hz;
        b.cruise_hz  = g_move.cruise_hz;
        b.accel_sps2 = g_move.accel_sps2;
        b.dir_mask   = g_move.dir_mask;
        b.flags      = 0x07U;  // LA (bit 0) + S-curve (bit 1) + Input Shaping (bit 2)

        bool block_has_steps = false;
        for (uint8_t i = 0U; i < 4U; ++i) {
            const uint64_t abs_d = static_cast<uint64_t>(labs(g_move.total_delta[i]));
            const uint32_t steps_k = static_cast<uint32_t>((abs_d * (k + 1U)) / n - (abs_d * k) / n);
            b.steps[i] = steps_k;
            if (steps_k != 0U) {
                block_has_steps = true;
            }
        }

        float   seg_frac    = 0.0f;
        float   seg_comp    = 0.0f;
        int32_t seg_z_abs   = 0;
        int32_t seg_z_delta = 0;

        if (g_move.mesh_split) {
            const bool last = ((k + 1U) == n);
            seg_frac = static_cast<float>(k + 1U) / static_cast<float>(n);

            float seg_pos[3];
            for (uint8_t i = 0U; i < 3U; ++i) {
                seg_pos[i] = last ? g_move.target_pos[i]
                                  : (g_move.start_pos[i] + ((g_move.target_pos[i] - g_move.start_pos[i]) * seg_frac));
            }
            seg_comp = last ? g_move.comp_target : mc_zcomp_target(seg_pos[0], seg_pos[1], seg_pos[2]);

            seg_z_abs   = static_cast<int32_t>(lroundf((seg_pos[2] + seg_comp) * g_move.spmm[2]));
            seg_z_delta = seg_z_abs - g_move.z_prev_abs;

            b.steps[2] = static_cast<uint32_t>(labs(seg_z_delta));
            // Z direction may differ for each segment
            b.dir_mask = static_cast<uint8_t>(b.dir_mask & ~(1U << 2));
            if (seg_z_delta > 0) {
                b.dir_mask = static_cast<uint8_t>(b.dir_mask | (1U << 2));
            }
            if (b.steps[2] != 0U) {
                block_has_steps = true;
            }
        }

        if (!block_has_steps) {
            g_move.current_block_k++;
            continue;
        }

        const bool virt = mc_kin_virtual_get();   // Step 15.2
        bool pushed = true;
        if (virt) {
            mc_kin_virtual_account(b.steps, b.dir_mask);
        } else {
            pushed = mc_mq_push(b);
        }
        if (!pushed) {
            restore_partial_position();
            record_refuse(6U);
            return GcodeStatus::Error;
        }

        g_move.current_block_k++;
        mc_dbg_167_gm_segments += 1U;
        if (!virt) {
            mc_dbg_112_mq_run = 1U;
        }

        for (uint8_t i = 0U; i < 4U; ++i) {
            if (b.steps[i] != 0U) {
                const bool positive = (g_move.mesh_split && (i == 2U)) ? (seg_z_delta > 0)
                                                                      : (g_move.total_delta[i] >= 0);
                g_move.queued_steps[i] += positive ? static_cast<int32_t>(b.steps[i])
                                                   : -static_cast<int32_t>(b.steps[i]);
            }
        }

        if (g_move.mesh_split) {
            g_move.z_prev_abs = seg_z_abs;
            g_move.last_frac  = seg_frac;
            g_move.last_comp  = seg_comp;
            mc_dbg_602_ml_seg_cnt += 1U;
            if ((k + 1U) == ((n + 1U) / 2U)) {
                mc_dbg_630_ml_mid_corr_um = to_um(seg_comp);
            }
        }
    }

    if (g_move.current_block_k < g_move.num_blocks) {
        return GcodeStatus::Busy;
    }

    for (uint8_t i = 0U; i < 4U; ++i) {
        mc_position_set(i, g_move.target_pos[i]);
    }
    mc_zcomp_commit(g_move.comp_target);

    const bool has_xy_extrude = ((g_move.total_delta[0] != 0) || (g_move.total_delta[1] != 0)) && (g_move.total_delta[3] > 0);
    if (has_xy_extrude) {
        // Step 9.4: Record extrusion move (file print condition added in step 12)
        mc_print_note_extrusion();
    }

    mc_dbg_164_gm_result   = 1U;
    mc_dbg_165_gm_accepted += 1U;
    return GcodeStatus::Done;
}

}  // namespace mc
