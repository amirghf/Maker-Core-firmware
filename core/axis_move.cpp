// Single or multi-axis movement with constant or trapezoidal speed (steps 5.3, 5.4, 5.5, and 5.7). No ST headers included here.
#include "axis_move.h"
#include "step_gen.h"
#include "stepper_out.h"
#include "planner.h"
#include "hal_step_timer.h"
#include "error.h"
#include "../config/mc_config.h"

// Debug variables; visible in CubeIDE with Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_80_mv_arm        = 0;  // For testing: writable. 1 = motion allowed. 0 = all disabled; when zeroed, motion stops and motors disengage. Initial value after boot comes from MC_MOTION_ARM_AT_BOOT.
volatile uint32_t mc_dbg_81_mv_axis       = 0;  // For testing: writable. Axis: 0 = X, 1 = Y, 2 = Z, 3 = E.
volatile uint32_t mc_dbg_82_mv_dir        = 0;  // For testing: writable. Direction: 1 = positive (forward), 0 = negative.
volatile uint32_t mc_dbg_83_mv_steps      = 0;  // For testing: writable. Number of move steps.
volatile uint32_t mc_dbg_84_mv_rate_hz    = 0;  // For testing: writable. Rate (steps per second).
volatile uint32_t mc_dbg_85_mv_start      = 0;  // For testing: writable. Setting to 1 starts motion and self-clears to 0.
volatile uint32_t mc_dbg_86_mv_abort      = 0;  // For testing: writable. Setting to 1 aborts motion and self-clears to 0.
volatile uint32_t mc_dbg_87_mv_state      = 0;  // For testing: read-only. 0 idle, 1 moving, 2 done, 3 aborted, 4 refused.
volatile int32_t  mc_dbg_88_mv_pos_steps  = 0;  // For testing: read-only. Position of selected axis in steps (signed).
volatile uint32_t mc_dbg_89_mv_refused    = 0;  // For testing: read-only. Number of refused requests.
volatile uint32_t mc_dbg_90_mv_reason     = 0;  // For testing: read-only. Reason for last refusal (1 killed, 2 axis, 3 zero steps, 4 too many steps, 5 rate, 6 busy, 7 arm, 8 start failed, 9 accel).
volatile uint32_t mc_dbg_91_mv_done_steps = 0;  // For testing: read-only. Steps completed in last motion (completed or aborted).

volatile uint32_t mc_dbg_92_ac_start_hz = 0;  // For testing: writable. Start and end rate for trapezoidal motion (steps per second) -- step 5.4.
volatile uint32_t mc_dbg_93_ac_accel    = 0;  // For testing: writable. Acceleration (steps per second squared).
volatile uint32_t mc_dbg_94_ac_go       = 0;  // For testing: writable. Setting to 1 starts trapezoidal motion and self-clears to 0. Constant speed rate is read from mc_dbg_84_mv_rate_hz.

volatile uint32_t mc_dbg_100_mx_steps_x = 0;  // For testing: writable. X steps in multi-axis motion (step 5.5).
volatile uint32_t mc_dbg_101_mx_steps_y = 0;  // For testing: writable. Y steps in multi-axis motion.
volatile uint32_t mc_dbg_102_mx_steps_z = 0;  // For testing: writable. Z steps in multi-axis motion.
volatile uint32_t mc_dbg_103_mx_steps_e = 0;  // For testing: writable. E steps in multi-axis motion.
volatile uint32_t mc_dbg_104_mx_dirs    = 0;  // For testing: writable. Direction mask: bit 0 = X, bit 1 = Y, bit 2 = Z, bit 3 = E; 1 = positive. (e.g. 3 means X and Y positive, Z and E negative)
volatile uint32_t mc_dbg_105_mx_go      = 0;  // For testing: writable. Setting to 1 starts multi-axis motion and self-clears to 0. Primary axis rate is read from mc_dbg_84_mv_rate_hz, start rate from mc_dbg_92_ac_start_hz, and acceleration from mc_dbg_93_ac_accel.
}

namespace mc {
namespace {

MoveState g_state      = MoveState::Idle;
StepAxis  g_axis       = StepAxis::X;
bool      g_forward    = true;
uint32_t  g_total      = 0U;
int32_t   g_pos[4]     = {0, 0, 0, 0};
bool      g_prev_armed = false;

bool      g_multi_move = false;   // Is current move multi-axis? (step 5.5)
uint8_t   g_dir_mask   = 0U;      // Direction mask for multi-axis move (step 5.5)
bool      g_plan_move  = false;   // Is current move a chained execution from planner queue? (step 5.7)

// Adds completed planner execution steps to position (only when step generator is idle) -- step 5.7
void merge_plan_delta() {
    if (mc_stepgen_busy()) {
        return;
    }
    for (uint8_t i = 0U; i < 4U; ++i) {
        g_pos[i] += mc_stepgen_plan_take_delta(static_cast<StepAxis>(i));
    }
}

// Records a refused request. Does not change state to Refused if motion is in progress.
void note_refused(MoveRefuse why) {
    mc_dbg_89_mv_refused = mc_dbg_89_mv_refused + 1U;
    mc_dbg_90_mv_reason  = static_cast<uint32_t>(why);
    if (g_state != MoveState::Moving) {
        g_state = MoveState::Refused;
    }
}

// Current move ended or was aborted; calculates completed steps and updates position.
void close_move() {
    const uint32_t left  = mc_stepgen_remaining();
    if (g_plan_move) {
        // Step 5.7: Position comes from step generator total; completed steps belong to last block
        const uint32_t blk  = mc_stepgen_block_total();
        mc_dbg_91_mv_done_steps = (left <= blk) ? (blk - left) : 0U;
        merge_plan_delta();
        g_plan_move = false;
        g_state = (left == 0U) ? MoveState::Done : MoveState::Aborted;
        return;
    }
    const uint32_t done  = (left <= g_total) ? (g_total - left) : 0U;
    if (g_multi_move) {
        // Step 5.5: Position of each axis from actual pulses of that axis
        for (uint8_t i = 0U; i < 4U; ++i) {
            const int32_t e = static_cast<int32_t>(mc_stepgen_axis_emitted(static_cast<StepAxis>(i)));
            const bool fwd  = (((g_dir_mask >> i) & 1U) != 0U);
            g_pos[i] += fwd ? e : -e;
        }
    } else {
        const int32_t  delta = static_cast<int32_t>(done);
        const uint8_t  idx   = static_cast<uint8_t>(g_axis);
        g_pos[idx] += g_forward ? delta : -delta;
    }
    mc_dbg_91_mv_done_steps = done;    // Completed steps on primary axis
    g_state = (left == 0U) ? MoveState::Done : MoveState::Aborted;
}

// Updates read-only debug variables.
void update_debug() {
    mc_dbg_87_mv_state = static_cast<uint32_t>(g_state);
    const uint32_t sel = mc_dbg_81_mv_axis;
    mc_dbg_88_mv_pos_steps = (sel < 4U) ? mc_axis_position_steps(static_cast<StepAxis>(sel)) : 0;
}

}  // namespace

void mc_axis_move_init() {
    g_state      = MoveState::Idle;
    g_axis       = StepAxis::X;
    g_forward    = true;
    g_total      = 0U;
    g_prev_armed = false;
    for (uint8_t i = 0U; i < 4U; ++i) {
        g_pos[i] = 0;
    }
    mc_dbg_80_mv_arm        = static_cast<uint32_t>(MC_MOTION_ARM_AT_BOOT);
    mc_dbg_81_mv_axis       = 0U;
    mc_dbg_82_mv_dir        = 0U;
    mc_dbg_83_mv_steps      = 0U;
    mc_dbg_84_mv_rate_hz    = 0U;
    mc_dbg_85_mv_start      = 0U;
    mc_dbg_86_mv_abort      = 0U;
    mc_dbg_87_mv_state      = 0U;
    mc_dbg_88_mv_pos_steps  = 0;
    mc_dbg_89_mv_refused    = 0U;
    mc_dbg_90_mv_reason     = 0U;
    mc_dbg_91_mv_done_steps = 0U;

    mc_dbg_92_ac_start_hz   = 0U;
    mc_dbg_93_ac_accel      = 0U;
    mc_dbg_94_ac_go         = 0U;

    g_multi_move = false;
    g_dir_mask   = 0U;
    g_plan_move  = false;
    mc_dbg_100_mx_steps_x = 0U;
    mc_dbg_101_mx_steps_y = 0U;
    mc_dbg_102_mx_steps_z = 0U;
    mc_dbg_103_mx_steps_e = 0U;
    mc_dbg_104_mx_dirs    = 0U;
    mc_dbg_105_mx_go      = 0U;
}

bool mc_axis_move_start(StepAxis axis, bool forward, uint32_t steps, uint32_t rate_hz) {
    const uint8_t idx = static_cast<uint8_t>(axis);

    if (mc_is_killed()) {
        note_refused(MoveRefuse::Killed);
        return false;
    }
    if (idx >= static_cast<uint8_t>(StepAxis::Count)) {
        note_refused(MoveRefuse::BadAxis);
        return false;
    }
    if (steps == 0U) {
        note_refused(MoveRefuse::ZeroSteps);
        return false;
    }
    if (steps > kAxisMoveMaxSteps) {
        note_refused(MoveRefuse::TooManySteps);
        return false;
    }
    if ((rate_hz < kStepTimerMinHz) || (rate_hz > kAxisMoveMaxRateHz)) {
        note_refused(MoveRefuse::BadRate);
        return false;
    }
    if ((g_state == MoveState::Moving) || mc_stepgen_busy()) {
        note_refused(MoveRefuse::Busy);
        return false;
    }
    if (!mc_motor_enable(axis, true)) {
        note_refused(MoveRefuse::Killed);
        return false;
    }

    g_axis       = axis;
    g_forward    = forward;
    g_total      = steps;
    g_multi_move = false;   // Step 5.5: Single-axis move
    g_plan_move  = false;   // Step 5.7
    merge_plan_delta();
    if (!mc_stepgen_start(axis, forward, steps, rate_hz)) {
        note_refused(MoveRefuse::StartFailed);
        return false;
    }

    g_state = MoveState::Moving;
    mc_dbg_91_mv_done_steps = 0U;
    return true;
}

bool mc_axis_move_start_ramp(StepAxis axis, bool forward, uint32_t steps,
                             uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2) {
    const uint8_t idx = static_cast<uint8_t>(axis);

    if (mc_is_killed()) {
        note_refused(MoveRefuse::Killed);
        return false;
    }
    if (idx >= static_cast<uint8_t>(StepAxis::Count)) {
        note_refused(MoveRefuse::BadAxis);
        return false;
    }
    if (steps == 0U) {
        note_refused(MoveRefuse::ZeroSteps);
        return false;
    }
    if (steps > kAxisMoveMaxSteps) {
        note_refused(MoveRefuse::TooManySteps);
        return false;
    }
    if ((start_hz < kStepTimerMinHz) || (cruise_hz > kAxisMoveMaxRateHz) || (start_hz > cruise_hz)) {
        note_refused(MoveRefuse::BadRate);
        return false;
    }
    if ((accel_sps2 < kAxisAccelMinSps2) || (accel_sps2 > kAxisAccelMaxSps2)) {
        note_refused(MoveRefuse::BadAccel);
        return false;
    }
    if ((g_state == MoveState::Moving) || mc_stepgen_busy()) {
        note_refused(MoveRefuse::Busy);
        return false;
    }
    if (!mc_motor_enable(axis, true)) {
        note_refused(MoveRefuse::Killed);
        return false;
    }

    g_axis       = axis;
    g_forward    = forward;
    g_total      = steps;
    g_multi_move = false;   // Step 5.5: Single-axis move
    g_plan_move  = false;   // Step 5.7
    merge_plan_delta();
    if (!mc_stepgen_start_ramp(axis, forward, steps, start_hz, cruise_hz, accel_sps2)) {
        note_refused(MoveRefuse::StartFailed);
        return false;
    }

    g_state = MoveState::Moving;
    mc_dbg_91_mv_done_steps = 0U;
    return true;
}

bool mc_axis_move_start_multi(const uint32_t* steps, uint8_t dir_mask,
                              uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2) {
    if (mc_is_killed()) {
        note_refused(MoveRefuse::Killed);
        return false;
    }

    uint32_t total = 0U;
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (steps[i] > kAxisMoveMaxSteps) {
            note_refused(MoveRefuse::TooManySteps);
            return false;
        }
        if (steps[i] > total) {
            total = steps[i];
        }
    }
    if (total == 0U) {
        note_refused(MoveRefuse::ZeroSteps);
        return false;
    }
    if ((start_hz < kStepTimerMinHz) || (cruise_hz > kAxisMoveMaxRateHz) || (start_hz > cruise_hz)) {
        note_refused(MoveRefuse::BadRate);
        return false;
    }
    if ((accel_sps2 < kAxisAccelMinSps2) || (accel_sps2 > kAxisAccelMaxSps2)) {
        note_refused(MoveRefuse::BadAccel);
        return false;
    }
    if ((g_state == MoveState::Moving) || mc_stepgen_busy()) {
        note_refused(MoveRefuse::Busy);
        return false;
    }
    // Enable drivers only for axes with non-zero steps
    for (uint8_t i = 0U; i < 4U; ++i) {
        if ((steps[i] != 0U) && !mc_motor_enable(static_cast<StepAxis>(i), true)) {
            mc_motor_disable_all();
            note_refused(MoveRefuse::Killed);
            return false;
        }
    }

    g_total      = total;
    g_dir_mask   = static_cast<uint8_t>(dir_mask & 0x0FU);
    g_multi_move = true;
    g_plan_move  = false;   // Step 5.7
    merge_plan_delta();
    if (!mc_stepgen_start_multi(steps, g_dir_mask, start_hz, cruise_hz, accel_sps2)) {
        g_multi_move = false;
        note_refused(MoveRefuse::StartFailed);
        return false;
    }

    g_state = MoveState::Moving;
    mc_dbg_91_mv_done_steps = 0U;
    return true;
}

bool mc_axis_move_start_plan() {
    if (mc_is_killed()) {
        note_refused(MoveRefuse::Killed);
        return false;
    }
    if ((g_state == MoveState::Moving) || mc_stepgen_busy()) {
        note_refused(MoveRefuse::Busy);
        return false;
    }
    if (mc_plan_count() == 0U) {
        note_refused(MoveRefuse::ZeroSteps);
        return false;
    }
    merge_plan_delta();   // Position from previous executions
    g_multi_move = false;
    g_plan_move  = true;
    if (!mc_stepgen_plan_start()) {
        g_plan_move = false;
        note_refused(MoveRefuse::StartFailed);
        return false;
    }
    g_state = MoveState::Moving;
    mc_dbg_91_mv_done_steps = 0U;
    return true;
}

void mc_axis_move_abort() {
    if (g_state != MoveState::Moving) {
        return;
    }
    mc_stepgen_stop();
    close_move();
}

bool mc_axis_move_busy() {
    return g_state == MoveState::Moving;
}

int32_t mc_axis_position_steps(StepAxis axis) {
    const uint8_t idx = static_cast<uint8_t>(axis);
    if (idx >= static_cast<uint8_t>(StepAxis::Count)) {
        return 0;
    }
    return g_pos[idx] + mc_stepgen_plan_delta(axis);   // Step 5.7: Includes unmerged planner blocks
}

MoveState mc_axis_move_state() {
    return g_state;
}

void mc_axis_move_poll() {
    // 1) If arm is not 1: abort motion, disable motors (only when newly transitioned from 1 to non-1), refuse requests
    if (mc_dbg_80_mv_arm != 1U) {
        if (g_state == MoveState::Moving) {
            mc_axis_move_abort();
        }
        if (g_prev_armed) {
            mc_motor_disable_all();
        }
        if (mc_dbg_85_mv_start == 1U) {
            mc_dbg_85_mv_start = 0U;
            note_refused(MoveRefuse::NotArmed);
        }
        if (mc_dbg_94_ac_go == 1U) {
            mc_dbg_94_ac_go = 0U;
            note_refused(MoveRefuse::NotArmed);
        }
        if (mc_dbg_105_mx_go == 1U) {
            mc_dbg_105_mx_go = 0U;
            note_refused(MoveRefuse::NotArmed);
        }
        mc_dbg_86_mv_abort = 0U;
        g_prev_armed = false;
        update_debug();
        return;
    }
    g_prev_armed = true;

    // 2) If board is killed: abort motion and clear requests
    if (mc_is_killed()) {
        if (g_state == MoveState::Moving) {
            mc_axis_move_abort();
        }
        mc_dbg_85_mv_start = 0U;
        mc_dbg_94_ac_go    = 0U;
        mc_dbg_105_mx_go   = 0U;
        mc_dbg_86_mv_abort = 0U;
        update_debug();
        return;
    }

    // 3) Abort request
    if (mc_dbg_86_mv_abort == 1U) {
        mc_dbg_86_mv_abort = 0U;
        mc_axis_move_abort();
    }

    // 4) Motion completion detection (step generator no longer busy)
    if ((g_state == MoveState::Moving) && !mc_stepgen_busy()) {
        close_move();
    }
    merge_plan_delta();   // Step 5.7

    // 5) Start request
    if (mc_dbg_85_mv_start == 1U) {
        mc_dbg_85_mv_start = 0U;
        if (mc_dbg_81_mv_axis > 3U) {
            note_refused(MoveRefuse::BadAxis);
        } else {
            mc_axis_move_start(static_cast<StepAxis>(mc_dbg_81_mv_axis),
                               (mc_dbg_82_mv_dir != 0U),
                               mc_dbg_83_mv_steps,
                               mc_dbg_84_mv_rate_hz);
        }
    }

    // 6) Start request for trapezoidal motion (step 5.4)
    if (mc_dbg_94_ac_go == 1U) {
        mc_dbg_94_ac_go = 0U;
        if (mc_dbg_81_mv_axis > 3U) {
            note_refused(MoveRefuse::BadAxis);
        } else {
            mc_axis_move_start_ramp(static_cast<StepAxis>(mc_dbg_81_mv_axis),
                                    (mc_dbg_82_mv_dir != 0U),
                                    mc_dbg_83_mv_steps,
                                    mc_dbg_92_ac_start_hz,
                                    mc_dbg_84_mv_rate_hz,
                                    mc_dbg_93_ac_accel);
        }
    }

    // 7) Start request for multi-axis motion (step 5.5)
    if (mc_dbg_105_mx_go == 1U) {
        mc_dbg_105_mx_go = 0U;
        const uint32_t mx_steps[4] = {mc_dbg_100_mx_steps_x, mc_dbg_101_mx_steps_y,
                                      mc_dbg_102_mx_steps_z, mc_dbg_103_mx_steps_e};
        mc_axis_move_start_multi(mx_steps,
                                 static_cast<uint8_t>(mc_dbg_104_mx_dirs & 0x0FU),
                                 mc_dbg_92_ac_start_hz,
                                 mc_dbg_84_mv_rate_hz,
                                 mc_dbg_93_ac_accel);
    }

    update_debug();
}

}  // namespace mc
