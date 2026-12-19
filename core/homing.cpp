// Homing (step 6.3, 6.7, and 15.7-B-4): Unified multi-mechanism homing (Cartesian, Core, Delta, SCARA, Polar).
#include "homing.h"
#include "home_kin.h"
#include "home_virtual.h"
#include "../config/mc_config.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "motion_limits.h"
#include "motion_queue.h"
#include "planner.h"
#include "axis_move.h"
#include "stepper_out.h"
#include "hal_step_timer.h"
#include "endstop.h"
#include "endstop_guard.h"
#include "step_gen.h"
#include "error.h"
#include "log.h"
#include "soft_limits.h"
#include "probe.h"
#include "zcomp.h"
#include "bed_mesh.h"
#include "bltouch.h"
#include "alert.h"
#include "motion_cmd.h"
#include <math.h>
#include <stdlib.h>

// Debug variables; visible in CubeIDE via Live Expressions. Numbers are permanent.
extern "C" {
volatile uint32_t mc_dbg_206_hm_state        = 0;    // Read-only: G28 state (0 Idle, 1 Working, 2 Done, 3 Error)
volatile uint32_t mc_dbg_207_hm_axis         = 255;  // Read-only: currently homed axis (0 X, 1 Y, 2 Z, 255 none)
volatile uint32_t mc_dbg_208_hm_stage        = 0;    // Read-only: stage (0 None, 1 WaitIdle, 2 Release, 3 Fast, 4 BackOff, 5 Slow, 6 SafeX, 7 SafeY, 8 Deploy, 9 Stow, 10 AlarmRelease, 11 StowAgain, 12 ProbeReset, 13 ProbeRedeploy, 14 PreRelease, 15 PreStow, 16 ZLift, 17 SafeXY_G0)
volatile uint32_t mc_dbg_209_hm_result       = 0;    // Read-only: last G28 result
volatile uint32_t mc_dbg_210_hm_homed_mask   = 0;    // Read-only: homed axes mask (bit 0 X, 1 Y, 2 Z)
volatile uint32_t mc_dbg_211_hm_runs         = 0;    // Read-only: count of G28s completed successfully
volatile uint32_t mc_dbg_212_hm_cap_mm       = 0;    // Read-write: fast search max distance cap (mm). 0 = default
volatile uint32_t mc_dbg_213_hm_fast_um      = 0;    // Read-only: distance traveled in last fast stage (micrometers)
volatile uint32_t mc_dbg_214_hm_slow_um      = 0;    // Read-only: distance traveled in last slow stage (micrometers)
volatile int32_t  mc_dbg_249_hm_z_set_um    = 0;    // Read-only: Z position set after last successful Z homing (micrometers)
volatile uint32_t mc_dbg_250_hm_post_stow_hi = 0;   // Read-only: 1 means probe signal was still HIGH after first Stow in last Z homing
volatile uint32_t mc_dbg_251_hm_reset_cnt    = 0;    // Read-only: probe reset count
volatile uint32_t mc_dbg_447_hm_prerel_cnt   = 0;    // Read-only: AlarmRelease pre-sequence count
volatile uint32_t mc_dbg_449_hm_alarm_seen   = 0;    // Read-only: probe signal seen HIGH before reset
volatile uint32_t mc_dbg_450_hm_zlift_um      = 0;    // Read-only: Z lift amount before last homing (micrometers)
volatile uint32_t mc_dbg_498_hm_zlift_skip_cnt = 0;   // Read-only: Z lift skipped count
volatile uint32_t mc_dbg_499_hm_zlift_known    = 0;   // Read-only: 1 = board knows Z has lifted

volatile uint32_t mc_dbg_688_hm_mech        = 0U;   // Read-only: mechanism ID of last G28 (0..9)
volatile int32_t  mc_dbg_689_hm_pose_x_um    = 0;    // Read-only: set X pose at end of last G28 (micrometers)
volatile int32_t  mc_dbg_690_hm_pose_y_um    = 0;    // Read-only: set Y pose
volatile int32_t  mc_dbg_691_hm_pose_z_um    = 0;    // Read-only: set Z pose
volatile uint32_t mc_dbg_692_hm_pose_err_um = 0U;   // Read-only: max round-trip error in micrometers
volatile uint32_t mc_dbg_693_hm_hit_mask    = 0U;   // Read-only: hit pins mask during last approach/slow stage
volatile uint32_t mc_dbg_694_hm_subruns     = 0U;   // Read-only: sub-runs count in last G28 (Delta: 2..6)

extern volatile uint32_t mc_dbg_80_mv_arm;
extern volatile uint32_t mc_dbg_112_mq_run;
}

namespace mc {
namespace {

bool  g_z_lift_done   = false;
float g_z_lift_ref_mm = 0.0f;

// Z homing safe point (mm)
constexpr float kSafeHomeXMm = MC_SAFE_HOME_X_MM;
constexpr float kSafeHomeYMm = MC_SAFE_HOME_Y_MM;

enum class Stage : uint8_t {
    Idle          = 0,
    WaitIdle      = 1,
    Release       = 2,
    Fast          = 3,
    BackOff       = 4,
    Slow          = 5,
    SafeX         = 6,
    SafeY         = 7,
    Deploy        = 8,
    Stow          = 9,
    AlarmRelease  = 10,
    StowAgain     = 11,
    ProbeReset    = 12,
    ProbeRedeploy = 13,
    PreRelease    = 14,
    PreStow       = 15,
    ZLift         = 16,
    SafeXY_G0     = 17
};

constexpr uint32_t kStateIdle  = 0U;
constexpr uint32_t kStateBusy  = 1U;
constexpr uint32_t kStateDone  = 2U;
constexpr uint32_t kStateError = 3U;

constexpr uint32_t kResOk                    = 1U;
constexpr uint32_t kResNotArmed              = 2U;
constexpr uint32_t kResDriver                 = 3U;
constexpr uint32_t kResStuck                  = 4U;
constexpr uint32_t kResNotFound               = 5U;
constexpr uint32_t kResQueue                  = 6U;
constexpr uint32_t kResUnexpected             = 7U;
constexpr uint32_t kResZNeedsXYHomed          = 8U;
constexpr uint32_t kResSafePointOutOfBounds    = 9U;
constexpr uint32_t kResBltouchFail           = 10U;
constexpr uint32_t kResSignalPreDeployHigh   = 11U;
constexpr uint32_t kResSignalPostDeployHigh  = 12U;
constexpr uint32_t kResSignalPostStowHigh    = 13U;
constexpr uint32_t kResSignalPostResetHigh   = 14U;
constexpr uint32_t kResUnsafeProbePoint     = 15U;

struct MoveSpec {
    float   ratio[3];   // motor change (mm-eq) per 1 mm of stage travel, signed, direction included
    uint8_t watch;      // switches (pins) watched during this stage; 0 = none
};

struct InternalMove {
    GcodeCommand cmd;
    bool first_call;
    bool active;
};

struct Ctx {
    Stage        stage;
    uint8_t      sel_mask;         // Selected axes (bit 0 X, 1 Y, 2 Z)
    uint8_t      axis;             // Primary homing axis (0 X, 1 Y, 2 Z, 255 none)
    uint8_t      mv_axis;          // Master motor axis
    MoveSpec     spec;
    uint32_t     total_steps;      // Total steps of current stage
    uint32_t     queued_steps;     // Steps queued so far
    uint32_t     hit_seq;          // Endstop hit counter at start of stage
    float        feed_mm_s;        // Current stage feedrate
    int32_t      start_steps;      // Actual master motor steps at start of stage
    float        target_safe;      // Safe point move target
    bool         pin_out;          // Is BLTouch pin deployed?
    Mechanism    mech;             // Active mechanism for current G28
    HomeMode     mode;             // Homing mode for active mechanism
    uint8_t      delta_rem;        // Remaining towers mask for Delta homing (bit 0 A, 1 B, 2 C)
    uint32_t     sub_runs;         // Count of sub-runs in fast/slow stages
    uint8_t      accum_hit_mask;   // Accumulated hit mask during last approach/slow stage
};

Ctx          g               = {};
uint8_t      g_homed         = 0U;   // Homed axes mask
InternalMove g_internal_move = {};

uint32_t clamp_u32(long v, uint32_t lo, uint32_t hi) {
    if (v < static_cast<long>(lo)) { return lo; }
    if (v > static_cast<long>(hi)) { return hi; }
    return static_cast<uint32_t>(v);
}

// Abstraction helpers for real vs virtual mode
bool hm_endstop(uint8_t pin) {
    if (mc_hv_active()) {
        return mc_hv_endstop(pin);
    }
    return mc_endstop_triggered(pin);
}

bool hm_motor_enable(StepAxis axis, bool on) {
    if (mc_hv_active()) {
        return true;
    }
    return mc_motor_enable(axis, on);
}

bool hm_busy() {
    if (mc_hv_active()) {
        return mc_hv_stage_busy();
    }
    return mc_mq_busy();
}

uint32_t hm_hit_seq() {
    if (mc_hv_active()) {
        return mc_hv_hit_seq();
    }
    return mc_stepgen_endstop_hits();
}

uint8_t hm_hit_mask() {
    if (mc_hv_active()) {
        return mc_hv_hit_mask();
    }
    return static_cast<uint8_t>(mc_stepgen_endstop_last_mask() & 0x7U);
}

uint32_t hm_travelled_um(const MoveSpec& spec) {
    if (mc_hv_active()) {
        return mc_hv_travelled_um();
    }
    uint8_t master = 0U;
    for (uint8_t i = 1U; i < 3U; ++i) {
        if (fabsf(spec.ratio[i]) > fabsf(spec.ratio[master])) {
            master = i;
        }
    }
    if (fabsf(spec.ratio[master]) < 1.0e-5f) {
        return 0U;
    }
    const int32_t d = mc_axis_position_steps(static_cast<StepAxis>(master)) - g.start_steps;
    const float spmm = mc_mode_spmm_get(master);
    const float motor_mm = static_cast<float>(labs(d)) / spmm;
    const float stage_mm = motor_mm / fabsf(spec.ratio[master]);
    return static_cast<uint32_t>(lroundf(stage_mm * 1000.0f));
}

void prepare_g0_move(float x, float y, float z, float feed_mm_min) {
    g_internal_move.cmd = {};
    g_internal_move.cmd.letter = 'G';
    g_internal_move.cmd.number = 0U;
    g_internal_move.cmd.sub = -1;
    g_internal_move.cmd.params[0] = { 'X', true, x };
    g_internal_move.cmd.params[1] = { 'Y', true, y };
    g_internal_move.cmd.params[2] = { 'Z', true, z };
    g_internal_move.cmd.params[3] = { 'F', true, feed_mm_min };
    g_internal_move.cmd.param_count = 4U;
    g_internal_move.first_call = true;
    g_internal_move.active = true;
}

GcodeStatus drive_g0_move() {
    if (!g_internal_move.active) {
        return GcodeStatus::Done;
    }
    GcodeStatus s = mc_gmove_run(g_internal_move.cmd, g_internal_move.first_call);
    g_internal_move.first_call = false;

    if (s == GcodeStatus::Busy) {
        return GcodeStatus::Busy;
    }

    if (s == GcodeStatus::Error) {
        g_internal_move.active = false;
        return GcodeStatus::Error;
    }

    if (hm_busy()) {
        return GcodeStatus::Busy;
    }

    g_internal_move.active = false;
    return GcodeStatus::Done;
}

bool push_blocks() {
    float max_feed = g.feed_mm_s;
    for (uint8_t i = 0U; i < 3U; ++i) {
        if (fabsf(g.spec.ratio[i]) > 1.0e-5f) {
            const float vmax = mc_mlim_feed_get(i) / fabsf(g.spec.ratio[i]);
            if (vmax < max_feed) { max_feed = vmax; }
        }
    }

    const uint8_t master = g.mv_axis;
    float spmm_m = mc_mode_spmm_get(master);
    float master_ratio = fabsf(g.spec.ratio[master]);
    if (master_ratio < 1.0e-5f) { master_ratio = 1.0f; }

    MotionBlock b = {};
    b.flags = kMotionBlockFlagWatchOverride;
    b.watch_mask = g.spec.watch & 0x7U;

    for (uint8_t i = 0U; i < 3U; ++i) {
        float r = g.spec.ratio[i];
        if (fabsf(r) > 1.0e-5f) {
            float spmm_i = mc_mode_spmm_get(i);
            const uint64_t total_i = lroundf(static_cast<float>(g.total_steps) * (fabsf(r) / master_ratio) * (spmm_i / spmm_m));
            b.steps[i] = static_cast<uint32_t>(total_i);
            if (r > 0.0f) {
                b.dir_mask |= (1U << i);
            }
        } else {
            b.steps[i] = 0U;
        }
    }
    b.steps[3] = 0U;

    const uint32_t cruise = clamp_u32(lroundf(max_feed * master_ratio * spmm_m), 1U, kAxisMoveMaxRateHz);
    uint32_t start = clamp_u32(lroundf(mc_mlim_minfeed_get() * master_ratio * spmm_m), kStepTimerMinHz, cruise);
    if (start > cruise) { start = cruise; }
    const uint32_t accel = clamp_u32(lroundf(mc_mlim_acc_get(2U) * master_ratio * spmm_m), kAxisAccelMinSps2, kAxisAccelMaxSps2);

    b.start_hz   = start;
    b.cruise_hz  = cruise;
    b.accel_sps2 = accel;

    while ((g.queued_steps < g.total_steps) && (mc_plan_count() < (kPlanQueueSize - 1U))) {
        uint32_t n = g.total_steps - g.queued_steps;
        if (n > kAxisMoveMaxSteps) { n = kAxisMoveMaxSteps; }

        MotionBlock block = b;
        for (uint8_t i = 0U; i < 3U; ++i) {
            if (b.steps[master] > 0U) {
                block.steps[i] = static_cast<uint32_t>((static_cast<uint64_t>(b.steps[i]) * n) / b.steps[master]);
            }
        }

        if (!mc_mq_push(block)) { return false; }
        mc_dbg_112_mq_run = 1U;
        g.queued_steps += n;
    }
    return true;
}

bool start_stage_move(Stage s, const MoveSpec& spec, float dist_mm, float feed_mm_s) {
    g.stage       = s;
    g.spec        = spec;
    g.feed_mm_s   = feed_mm_s;
    g.hit_seq     = hm_hit_seq();

    uint8_t master = 0U;
    for (uint8_t i = 1U; i < 3U; ++i) {
        if (fabsf(spec.ratio[i]) > fabsf(spec.ratio[master])) {
            master = i;
        }
    }
    g.mv_axis     = master;
    g.start_steps = mc_axis_position_steps(static_cast<StepAxis>(master));
    mc_dbg_208_hm_stage = static_cast<uint32_t>(s);

    if (mc_hv_active()) {
        mc_hv_stage_begin(spec.ratio, spec.watch, dist_mm, feed_mm_s);
        return true;
    }

    // Enable drivers for all engaged motors
    for (uint8_t i = 0U; i < 3U; ++i) {
        if (fabsf(spec.ratio[i]) > 1.0e-5f) {
            if (!mc_motor_enable(static_cast<StepAxis>(i), true)) {
                return false;
            }
        }
    }

    float spmm_m = mc_mode_spmm_get(master);
    float master_ratio = fabsf(spec.ratio[master]);
    if (master_ratio < 1.0e-5f) { master_ratio = 1.0f; }

    g.total_steps  = clamp_u32(lroundf(dist_mm * master_ratio * spmm_m), 1U, 100000000U);
    g.queued_steps = 0U;

    return push_blocks();
}

GcodeStatus fail(uint32_t code, const char* text) {
    if (!mc_hv_active()) {
        mc_mq_clear();
        mc_eguard_resync();
    } else {
        mc_hv_stage_abort();
    }
    if (g.pin_out) {
        g.pin_out = false;
        (void)mc_bltouch_start(BltouchCmd::Stow);
    }
    if (g.axis < 3U) {
        g_homed = static_cast<uint8_t>(g_homed & ~(1U << g.axis));
    }
    if (g.mode == HomeMode::Towers) {
        // step 15.7-B-4: Delta moves all three towers together, so after a failed run no tower position is known
        g_homed = 0U;
    }
    g.stage = Stage::Idle;
    mc_dbg_208_hm_stage  = 0U;
    mc_dbg_206_hm_state  = kStateError;
    mc_dbg_209_hm_result = code;
    mc_log_value(LogLevel::Error, text, code);
    mc_alert_raise_id(AlertId::HomingFailed, text, code);
    return GcodeStatus::Error;
}

GcodeStatus start_z_bltouch() {
    if (!hm_motor_enable(StepAxis::Z, true)) {
        return fail(kResDriver, "homing: driver enable failed");
    }
    mc_dbg_449_hm_alarm_seen = hm_endstop(2U) ? 1U : 0U;
    g.pin_out = true;
    g.stage = Stage::PreRelease;
    mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::PreRelease);
    mc_dbg_447_hm_prerel_cnt = mc_dbg_447_hm_prerel_cnt + 1U;
    if (!mc_bltouch_start(BltouchCmd::AlarmRelease)) {
        return fail(kResBltouchFail, "homing: bltouch pre-release start failed");
    }
    return GcodeStatus::Busy;
}

GcodeStatus start_z_deploy() {
    if (hm_endstop(2U)) {
        return fail(kResSignalPreDeployHigh, "homing: probe signal high before deploy");
    }
    if (!hm_motor_enable(StepAxis::Z, true)) {
        return fail(kResDriver, "homing: driver enable failed");
    }
    g.stage = Stage::Deploy;
    mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::Deploy);
    g.pin_out = true;
    if (!mc_bltouch_start(BltouchCmd::Deploy)) {
        return fail(kResBltouchFail, "homing: bltouch deploy start failed");
    }
    return GcodeStatus::Busy;
}

GcodeStatus start_z_probe_reset() {
    g.stage = Stage::ProbeReset;
    mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::ProbeReset);
    mc_dbg_251_hm_reset_cnt = mc_dbg_251_hm_reset_cnt + 1U;
    if (!mc_bltouch_start(BltouchCmd::AlarmRelease)) {
        return fail(kResBltouchFail, "homing: bltouch probe reset start failed");
    }
    return GcodeStatus::Busy;
}

GcodeStatus finish_homing_success() {
    g.axis    = 0xFFU;
    g.mv_axis = 0xFFU;
    g.stage   = Stage::Idle;
    mc_dbg_208_hm_stage  = 0U;
    mc_dbg_206_hm_state  = kStateDone;
    mc_dbg_209_hm_result = kResOk;
    mc_dbg_211_hm_runs   = mc_dbg_211_hm_runs + 1U;

    const Mechanism m = g.mech;
    mc_dbg_688_hm_mech = static_cast<uint32_t>(m);
    mc_dbg_689_hm_pose_x_um = static_cast<int32_t>(lroundf(mc_position_get(0U) * 1000.0f));
    mc_dbg_690_hm_pose_y_um = static_cast<int32_t>(lroundf(mc_position_get(1U) * 1000.0f));
    mc_dbg_691_hm_pose_z_um = static_cast<int32_t>(lroundf(mc_position_get(2U) * 1000.0f));

    float set_cart[3] = { mc_position_get(0U), mc_position_get(1U), mc_position_get(2U) };
    float set_motor[3], back_cart[3];
    if (mc_kin_inverse(m, set_cart, set_motor) && mc_kin_forward(m, set_motor, back_cart)) {
        float err_x = fabsf(back_cart[0] - set_cart[0]);
        float err_y = fabsf(back_cart[1] - set_cart[1]);
        float err_z = fabsf(back_cart[2] - set_cart[2]);
        float max_err = fmaxf(err_x, fmaxf(err_y, err_z));
        mc_dbg_692_hm_pose_err_um = static_cast<uint32_t>(lroundf(max_err * 1000.0f));
    } else {
        mc_dbg_692_hm_pose_err_um = 0U;
    }

    mc_dbg_693_hm_hit_mask = g.accum_hit_mask;
    mc_dbg_694_hm_subruns  = g.sub_runs;

#if (MC_MESH_REENABLE_AFTER_G28 == 0)
    mc_mesh_enabled_set(false);
#endif
#if (MC_BABY_RESET_ON_HOME == 1)
    mc_zcomp_baby_reset();
#endif
    return GcodeStatus::Done;
}

GcodeStatus start_delta_stage(Stage stage_type) {
    const Mechanism m = g.mech;
    MoveSpec spec = {};
    float dist = 0.0f;
    float feed = 0.0f;

    if (stage_type == Stage::Release) {
        for (uint8_t i = 0U; i < 3U; ++i) {
            spec.ratio[i] = -static_cast<float>(mc_hk_motor_dir(m, i));
        }
        spec.watch = 0U;
        dist = mc_hk_backoff(m, 0U);
        feed = mc_hk_slow_feed(m, 0U);
    } else if (stage_type == Stage::Fast) {
        for (uint8_t i = 0U; i < 3U; ++i) {
            if ((g.delta_rem & (1U << i)) != 0U) {
                spec.ratio[i] = static_cast<float>(mc_hk_motor_dir(m, i));
            } else {
                spec.ratio[i] = 0.0f;
            }
        }
        spec.watch = g.delta_rem;
        dist = mc_hk_search_max(m, 0U);
        const uint32_t ov = mc_dbg_212_hm_cap_mm;
        if ((ov > 0U) && (static_cast<float>(ov) < dist)) {
            dist = static_cast<float>(ov);
        }
        feed = mc_hk_fast_feed(m, 0U);
    } else if (stage_type == Stage::BackOff) {
        for (uint8_t i = 0U; i < 3U; ++i) {
            spec.ratio[i] = -static_cast<float>(mc_hk_motor_dir(m, i));
        }
        spec.watch = 0U;
        dist = mc_hk_backoff(m, 0U);
        feed = mc_hk_slow_feed(m, 0U);
    } else if (stage_type == Stage::Slow) {
        for (uint8_t i = 0U; i < 3U; ++i) {
            if ((g.delta_rem & (1U << i)) != 0U) {
                spec.ratio[i] = static_cast<float>(mc_hk_motor_dir(m, i));
            } else {
                spec.ratio[i] = 0.0f;
            }
        }
        spec.watch = g.delta_rem;
        dist = 2.0f * mc_hk_backoff(m, 0U);
        feed = mc_hk_slow_feed(m, 0U);
    }

    if (!start_stage_move(stage_type, spec, dist, feed)) {
        return fail(kResQueue, "homing: stage start failed");
    }
    return GcodeStatus::Busy;
}

GcodeStatus begin_next_axis() {
    const Mechanism m = g.mech;
    const HomeMode mode = g.mode;

    if (mode == HomeMode::Towers) {
        // Delta homing sequence
        if (g.stage == Stage::WaitIdle) {
            // Initial check: if any tower is already triggered, release first
            bool any_triggered = false;
            for (uint8_t i = 0U; i < 3U; ++i) {
                if (hm_endstop(i)) { any_triggered = true; break; }
            }
            if (any_triggered) {
                return start_delta_stage(Stage::Release);
            }
            g.delta_rem = 0x7U;
            return start_delta_stage(Stage::Fast);
        }
        if (g.stage == Stage::Release) {
            for (uint8_t i = 0U; i < 3U; ++i) {
                if (hm_endstop(i)) {
                    return fail(kResStuck, "homing: delta endstop stuck after release");
                }
            }
            g.delta_rem = 0x7U;
            return start_delta_stage(Stage::Fast);
        }
        if (g.stage == Stage::Fast) {
            g.delta_rem = 0x7U;
            return start_delta_stage(Stage::BackOff);
        }
        if (g.stage == Stage::BackOff) {
            g.delta_rem = 0x7U;
            return start_delta_stage(Stage::Slow);
        }
        if (g.stage == Stage::Slow) {
            float home_cart[3];
            mc_hk_home_cart(m, home_cart);
            mc_position_set(0U, home_cart[0]);
            mc_position_set(1U, home_cart[1]);
            mc_position_set(2U, home_cart[2]);
            g_homed = 0x7U;
            if (!mc_hv_active()) { mc_eguard_snapshot(); }
            return finish_homing_success();
        }
    }

    // CartesianAxes or Joints mode: find next axis in sel_mask
    uint8_t next = (g.axis == 0xFFU) ? 0U : static_cast<uint8_t>(g.axis + 1U);
    while ((next < 3U) && (((g.sel_mask >> next) & 1U) == 0U)) {
        ++next;
    }

    if (next >= 3U) {
        return finish_homing_success();
    }

    g.axis    = next;
    g.mv_axis = next;
    g_homed   = static_cast<uint8_t>(g_homed & ~(1U << next));

    if (next < 2U) {
        // X or Y axis / joint
        MoveSpec spec = {};
        if (mode == HomeMode::Joints) {
            spec.ratio[next] = static_cast<float>(mc_hk_motor_dir(m, next));
        } else {
            // CartesianAxes (Cartesian or Core)
            float axis_r[3];
            if (!mc_hk_axis_ratio(m, next, axis_r)) {
                return fail(kResUnexpected, "homing: axis ratio failed");
            }
            for (uint8_t i = 0U; i < 3U; ++i) {
                spec.ratio[i] = -axis_r[i];  // Move in negative Cartesian direction toward switch
            }
        }
        spec.watch = static_cast<uint8_t>(1U << next);

        const float backoff = mc_hk_backoff(m, next);
        const float slow_feed = mc_hk_slow_feed(m, next);

        if (hm_endstop(next)) {
            MoveSpec rel_spec = spec;
            for (uint8_t i = 0U; i < 3U; ++i) { rel_spec.ratio[i] = -spec.ratio[i]; }
            rel_spec.watch = 0U;
            if (!start_stage_move(Stage::Release, rel_spec, backoff, slow_feed)) {
                return fail(kResQueue, "homing: driver or queue enable failed");
            }
        } else {
            float cap_mm = mc_hk_search_max(m, next);
            const uint32_t ov = mc_dbg_212_hm_cap_mm;
            if ((ov > 0U) && (static_cast<float>(ov) < cap_mm)) {
                cap_mm = static_cast<float>(ov);
            }
            if (!start_stage_move(Stage::Fast, spec, cap_mm, mc_hk_fast_feed(m, next))) {
                return fail(kResQueue, "homing: driver or queue enable failed");
            }
        }
        return GcodeStatus::Busy;
    }

    // Z axis homing
    if (mode == HomeMode::Joints) {
        // SCARA and Polar: move X and Y to safe point using straight-line G0 move
        if (!mc_kin_area_allows_xy(m, kSafeHomeXMm, kSafeHomeYMm)) {
            return fail(kResSafePointOutOfBounds, "homing: safe point outside workspace shape");
        }
        g.stage = Stage::SafeXY_G0;
        mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::SafeXY_G0);
        prepare_g0_move(kSafeHomeXMm, kSafeHomeYMm, mc_position_get(2U), mc_hk_fast_feed(m, 0U) * 60.0f);
        return GcodeStatus::Busy;
    }

    // Cartesian / Core Z safe point move (X then Y)
    const float cur_x = mc_position_get(0U);
    if (fabsf(kSafeHomeXMm - cur_x) >= 0.01f) {
        MoveSpec spec = {};
        float axis_r[3];
        (void)mc_hk_axis_ratio(m, 0U, axis_r);
        const float dir = (kSafeHomeXMm > cur_x) ? 1.0f : -1.0f;
        for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = axis_r[i] * dir; }
        spec.watch = 0U;
        const float dist = fabsf(kSafeHomeXMm - cur_x);
        g.target_safe = kSafeHomeXMm;
        if (!start_stage_move(Stage::SafeX, spec, dist, mc_hk_fast_feed(m, 0U))) {
            return fail(kResQueue, "homing: driver or queue enable failed");
        }
        return GcodeStatus::Busy;
    }

    const float cur_y = mc_position_get(1U);
    if (fabsf(kSafeHomeYMm - cur_y) >= 0.01f) {
        MoveSpec spec = {};
        float axis_r[3];
        (void)mc_hk_axis_ratio(m, 1U, axis_r);
        const float dir = (kSafeHomeYMm > cur_y) ? 1.0f : -1.0f;
        for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = axis_r[i] * dir; }
        spec.watch = 0U;
        const float dist = fabsf(kSafeHomeYMm - cur_y);
        g.target_safe = kSafeHomeYMm;
        if (!start_stage_move(Stage::SafeY, spec, dist, mc_hk_fast_feed(m, 1U))) {
            return fail(kResQueue, "homing: driver or queue enable failed");
        }
        return GcodeStatus::Busy;
    }

    return start_z_bltouch();
}

GcodeStatus step_move() {
    // step 15.7-B-4: The homing axis (0=X, 1=Y, 2=Z). g.mv_axis is the master MOTOR index and must not be used here.
    const uint8_t a = (g.axis < 3U) ? g.axis : g.mv_axis;

    if (mc_is_killed() || (!mc_hv_active() && (mc_dbg_80_mv_arm != 1U))) {
        return fail(kResNotArmed, "homing: kill or arm off");
    }

    const bool busy_before = hm_busy();
    if (!mc_hv_active()) { mc_eguard_poll(); }

    const bool hit      = (hm_hit_seq() != g.hit_seq);
    const bool approach = (g.stage == Stage::Fast) || (g.stage == Stage::Slow);

    if (hit) {
        if (hm_busy()) { return GcodeStatus::Busy; }
        const uint8_t hit_pins = hm_hit_mask();
        g.accum_hit_mask |= hit_pins;

        if (!approach) {
            return fail(kResUnexpected, "homing: stop while backing off or moving to safe point");
        }

        if (g.mode == HomeMode::Towers) {
            // Delta homing sub-run hit
            const uint8_t hit_towers = hit_pins & g.delta_rem;
            if (hit_towers == 0U) {
                return fail(kResUnexpected, "homing: wrong endstop");
            }
            g.delta_rem = static_cast<uint8_t>(g.delta_rem & ~hit_towers);
            g.sub_runs += 1U;

            if (g.delta_rem != 0U) {
                // Towers remain: start next sub-run
                return start_delta_stage(g.stage);
            }

            // All towers hit in this stage!
            if (g.stage == Stage::Fast) {
                mc_dbg_213_hm_fast_um = hm_travelled_um(g.spec);
                g.delta_rem = 0x7U;
                return start_delta_stage(Stage::BackOff);
            }
            // Slow stage completed
            mc_dbg_214_hm_slow_um = hm_travelled_um(g.spec);
            return begin_next_axis();
        }

        // Cartesian / Core / Joints single-axis hit
        if ((hit_pins & (1U << g.axis)) == 0U) {
            return fail(kResUnexpected, "homing: wrong endstop");
        }
        const uint32_t um = hm_travelled_um(g.spec);
        if (g.stage == Stage::Fast) {
            mc_dbg_213_hm_fast_um = um;
            MoveSpec spec = g.spec;
            for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = -g.spec.ratio[i]; }
            spec.watch = 0U;
            start_stage_move(Stage::BackOff, spec, mc_hk_backoff(g.mech, g.axis), mc_hk_slow_feed(g.mech, g.axis));
            return GcodeStatus::Busy;
        }

        // Slow stage completed
        mc_dbg_214_hm_slow_um = um;
        if (g.axis < 2U) {
            if (g.mode == HomeMode::CartesianAxes) {
                mc_position_set(g.axis, 0.0f);
            } else if (g.axis == 1U) {
                // SCARA or Polar: set Cartesian home pose after both joints homed
                float home_cart[3];
                mc_hk_home_cart(g.mech, home_cart);
                mc_position_set(0U, home_cart[0]);
                mc_position_set(1U, home_cart[1]);
            }
            g_homed = static_cast<uint8_t>(g_homed | (1U << g.axis));
            if (!mc_hv_active()) { mc_eguard_snapshot(); }
            return begin_next_axis();
        }

        // Z slow completed: Z position = -Z offset
        const float z_set = -mc_probe_offset_get(2U);
        mc_position_set(2U, z_set);
        g_homed = static_cast<uint8_t>(g_homed | (1U << 2U));
        if (!mc_hv_active()) { mc_eguard_snapshot(); }
        mc_dbg_249_hm_z_set_um = static_cast<int32_t>(lroundf(z_set * 1000.0f));

        g.stage   = Stage::Stow;
        mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::Stow);
        g.pin_out = false;
        if (!mc_bltouch_start(BltouchCmd::Stow)) {
            return fail(kResBltouchFail, "homing: bltouch stow start failed");
        }
        return GcodeStatus::Busy;
    }

    if (!mc_hv_active()) {
        if (g.queued_steps < g.total_steps) {
            if (!push_blocks()) {
                return fail(kResQueue, "homing: queue refused");
            }
            return GcodeStatus::Busy;
        }
    }

    if (busy_before) { return GcodeStatus::Busy; }

    // All travel completed without hitting endstop
    if (approach) {
        return fail(kResNotFound, "homing: endstop not found");
    }

    if (g.mode == HomeMode::Towers) {
        // step 15.7-B-4: Delta: Release and BackOff finish without a hit. begin_next_axis() starts the next delta stage
        // (Release -> Fast, BackOff -> Slow) with all required towers watched.
        if ((g.stage == Stage::Release) || (g.stage == Stage::BackOff)) {
            return begin_next_axis();
        }
        return fail(kResUnexpected, "homing: unexpected delta stage end");
    }

    if (g.stage == Stage::SafeX) {
        mc_position_set(0U, g.target_safe);
        if (!mc_hv_active()) { mc_eguard_snapshot(); }

        const float cur_y = mc_position_get(1U);
        if (fabsf(kSafeHomeYMm - cur_y) >= 0.01f) {
            MoveSpec spec = {};
            float axis_r[3];
            (void)mc_hk_axis_ratio(g.mech, 1U, axis_r);
            const float dir = (kSafeHomeYMm > cur_y) ? 1.0f : -1.0f;
            for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = axis_r[i] * dir; }
            spec.watch = 0U;
            const float dist = fabsf(kSafeHomeYMm - cur_y);
            g.target_safe = kSafeHomeYMm;
            if (!start_stage_move(Stage::SafeY, spec, dist, mc_hk_fast_feed(g.mech, 1U))) {
                return fail(kResQueue, "homing: driver enable failed");
            }
            return GcodeStatus::Busy;
        }
        return start_z_bltouch();
    }

    if (g.stage == Stage::SafeY) {
        mc_position_set(1U, g.target_safe);
        if (!mc_hv_active()) { mc_eguard_snapshot(); }
        return start_z_bltouch();
    }

    if (g.stage == Stage::ZLift) {
        if ((g_homed & 0x4U) != 0U) {
            mc_position_set(2U, g.target_safe);
        } else {
            g_z_lift_done = true;
            g_z_lift_ref_mm = mc_position_get(2U);
        }
        if (!mc_hv_active()) { mc_eguard_snapshot(); }
        return begin_next_axis();
    }

    // Z after back-off: probe signal still HIGH -> reset probe
    if ((g.stage == Stage::BackOff) && (a == 2U)) {
        return start_z_probe_reset();
    }

    if (hm_endstop(a)) {
        return fail(kResStuck, "homing: endstop stuck");
    }

    if (g.stage == Stage::Release) {
        MoveSpec spec = g.spec;
        for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = -g.spec.ratio[i]; }
        spec.watch = static_cast<uint8_t>(1U << a);
        float cap_mm = mc_hk_search_max(g.mech, a);
        const uint32_t ov = mc_dbg_212_hm_cap_mm;
        if ((ov > 0U) && (static_cast<float>(ov) < cap_mm)) {
            cap_mm = static_cast<float>(ov);
        }
        start_stage_move(Stage::Fast, spec, cap_mm, mc_hk_fast_feed(g.mech, a));
    } else {
        // Back-off completed: slow stage
        MoveSpec spec = g.spec;
        for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = -g.spec.ratio[i]; }
        spec.watch = static_cast<uint8_t>(1U << a);
        start_stage_move(Stage::Slow, spec, mc_hk_backoff(g.mech, a) * 2.0f, mc_hk_slow_feed(g.mech, a));
    }
    return GcodeStatus::Busy;
}

}  // namespace

void mc_homing_note_z_driver_off() {
#if (MC_HOME_Z_LIFT_FORGET_ON_DISABLE != 0)
    g_z_lift_done   = false;
    g_z_lift_ref_mm = 0.0f;
#endif
}

void mc_homing_init() {
    g       = Ctx{};
    g.axis  = 0xFFU;
    g.mv_axis = 0xFFU;
    g_homed = 0U;
    g_z_lift_done   = false;
    g_z_lift_ref_mm = 0.0f;
    g_internal_move.active = false;

    mc_dbg_206_hm_state        = kStateIdle;
    mc_dbg_207_hm_axis         = 255U;
    mc_dbg_208_hm_stage        = 0U;
    mc_dbg_209_hm_result       = 0U;
    mc_dbg_210_hm_homed_mask   = 0U;
    mc_dbg_211_hm_runs         = 0U;
    mc_dbg_212_hm_cap_mm       = 0U;
    mc_dbg_213_hm_fast_um      = 0U;
    mc_dbg_214_hm_slow_um      = 0U;
    mc_dbg_249_hm_z_set_um     = 0;
    mc_dbg_250_hm_post_stow_hi = 0U;
    mc_dbg_251_hm_reset_cnt    = 0U;
    mc_dbg_447_hm_prerel_cnt   = 0U;
    mc_dbg_449_hm_alarm_seen   = 0U;
    mc_dbg_450_hm_zlift_um     = 0U;
    mc_dbg_498_hm_zlift_skip_cnt = 0U;
    mc_dbg_499_hm_zlift_known    = 0U;

    mc_dbg_688_hm_mech        = 0U;
    mc_dbg_689_hm_pose_x_um    = 0;
    mc_dbg_690_hm_pose_y_um    = 0;
    mc_dbg_691_hm_pose_z_um    = 0;
    mc_dbg_692_hm_pose_err_um = 0U;
    mc_dbg_693_hm_hit_mask    = 0U;
    mc_dbg_694_hm_subruns     = 0U;
}

void mc_homing_poll() {
    mc_dbg_207_hm_axis       = g.axis;
    mc_dbg_210_hm_homed_mask = g_homed;
    mc_dbg_499_hm_zlift_known = g_z_lift_done ? 1U : 0U;
}

uint8_t mc_homing_homed_mask() {
    return g_homed;
}

bool mc_homing_busy() {
    return (g.stage != Stage::Idle);
}

GcodeStatus mc_homing_run(const GcodeCommand& cmd, bool first_call) {
    if (first_call) {
        mc_zcomp_release();
        g = Ctx{};
        g.axis  = 0xFFU;
        g.mv_axis = 0xFFU;
        g.mech  = mc_kin_active();
        g.mode  = mc_hk_mode(g.mech);
        g.accum_hit_mask = 0U;
        g.sub_runs       = 0U;

        uint8_t sel = 0U;
        if (mc_gcode_has(cmd, 'X')) { sel = static_cast<uint8_t>(sel | 0x1U); }
        if (mc_gcode_has(cmd, 'Y')) { sel = static_cast<uint8_t>(sel | 0x2U); }
        if (mc_gcode_has(cmd, 'Z')) { sel = static_cast<uint8_t>(sel | 0x4U); }
        if (sel == 0U) { sel = 0x7U; }   // No parameter: all axes
        g.sel_mask = sel;

        g.stage = Stage::WaitIdle;
        mc_dbg_206_hm_state        = kStateBusy;
        mc_dbg_208_hm_stage        = 1U;
        mc_dbg_209_hm_result       = 0U;
        mc_dbg_213_hm_fast_um      = 0U;
        mc_dbg_214_hm_slow_um      = 0U;
        mc_dbg_250_hm_post_stow_hi = 0U;
        mc_dbg_251_hm_reset_cnt    = 0U;
        mc_dbg_449_hm_alarm_seen   = 0U;
        mc_dbg_450_hm_zlift_um     = 0U;
    }

    if (!mc_hv_active()) { mc_eguard_poll(); }

    switch (g.stage) {
        case Stage::WaitIdle:
            if (hm_busy()) { return GcodeStatus::Busy; }
            if (mc_is_killed() || (!mc_hv_active() && (mc_dbg_80_mv_arm != 1U))) {
                return fail(kResNotArmed, "homing: kill or arm off");
            }

            if (g.mode == HomeMode::Towers) {
                // Delta homing: always homes all three towers
                g.sel_mask = 0x7U;
            } else if ((g.sel_mask & 0x4U) != 0U) {
                // If Z selected: check X and Y homed, and safe point limits
                if (((g_homed | g.sel_mask) & 0x3U) != 0x3U) {
                    return fail(kResZNeedsXYHomed, "homing: z needs x y homed");
                }
                if (!mc_softlimit_allows(0U, kSafeHomeXMm) || !mc_softlimit_allows(1U, kSafeHomeYMm)) {
                    return fail(kResSafePointOutOfBounds, "homing: safe point outside soft limits");
                }
                if (!mc_probe_point_ok(kSafeHomeXMm, kSafeHomeYMm)) {
                    const float pr_x = kSafeHomeXMm + mc_probe_offset_get(0U);
                    const float pr_y = kSafeHomeYMm + mc_probe_offset_get(1U);
                    mc_probe_note_unsafe_refused(pr_x, pr_y);
                    mc_alert_raise(AlertLevel::Warning, "PROBE POINT OUTSIDE SAFE AREA", "CHECK M851 PROBE OFFSET AND POSITION");
                    return fail(kResUnsafeProbePoint, "homing: safe probe point outside safe area");
                }
            }

            if (!mc_hv_active()) { mc_eguard_snapshot(); }

            // Delta homing does not perform ZLift
            if (g.mode != HomeMode::Towers) {
                float lift_mm = 0.0f;
                if ((g_homed & 0x4U) == 0U) {
                    const float cur_z = mc_position_get(2U);
                    if (g_z_lift_done && (cur_z >= (g_z_lift_ref_mm - 0.05f))) {
                        lift_mm = 0.0f;
                        g.target_safe = cur_z;
                        mc_dbg_450_hm_zlift_um = 0U;
                        mc_dbg_498_hm_zlift_skip_cnt = mc_dbg_498_hm_zlift_skip_cnt + 1U;
                    } else {
                        lift_mm = MC_HOME_Z_LIFT_MM;
                        g.target_safe = cur_z + lift_mm;
                    }
                } else {
                    const float cur_z = mc_position_get(2U);
                    float target_z = MC_HOME_Z_LIFT_MM;
                    if (target_z > MC_SOFT_MAX_Z_MM) {
                        target_z = MC_SOFT_MAX_Z_MM;
                    }
                    if (cur_z < target_z) {
                        lift_mm = target_z - cur_z;
                        g.target_safe = target_z;
                    } else {
                        lift_mm = 0.0f;
                        g.target_safe = cur_z;
                    }
                }

                if (lift_mm > 0.01f) {
                    MoveSpec spec = {};
                    float axis_r[3];
                    if (!mc_hk_axis_ratio(g.mech, 2U, axis_r)) {
                        axis_r[0] = 0.0f; axis_r[1] = 0.0f; axis_r[2] = 1.0f;
                    }
                    for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = axis_r[i]; }
                    spec.watch = 0U;

                    if (!start_stage_move(Stage::ZLift, spec, lift_mm, MC_HOME_Z_LIFT_MM_S)) {
                        return fail(kResQueue, "homing: driver enable failed");
                    }
                    mc_dbg_450_hm_zlift_um = static_cast<uint32_t>(lroundf(lift_mm * 1000.0f));
                    return GcodeStatus::Busy;
                } else {
                    mc_dbg_450_hm_zlift_um = 0U;
                }
            }
            return begin_next_axis();

        case Stage::SafeXY_G0: {
            GcodeStatus s = drive_g0_move();
            if (s == GcodeStatus::Busy) { return GcodeStatus::Busy; }
            if (s == GcodeStatus::Error) {
                return fail(kResQueue, "homing: safe point G0 move failed");
            }
            return start_z_bltouch();
        }

        case Stage::ZLift:
        case Stage::SafeX:
        case Stage::SafeY:
        case Stage::Release:
        case Stage::Fast:
        case Stage::BackOff:
        case Stage::Slow:
            return step_move();

        case Stage::PreRelease:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            g.stage = Stage::PreStow;
            mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::PreStow);
            if (!mc_bltouch_start(BltouchCmd::Stow)) {
                return fail(kResBltouchFail, "homing: bltouch pre-stow start failed");
            }
            return GcodeStatus::Busy;

        case Stage::PreStow:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            return start_z_deploy();

        case Stage::Deploy:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            if (mc_bltouch_pin_state() != BltouchPin::Deployed) {
                return fail(kResBltouchFail, "homing: bltouch pin not deployed");
            }
            if (hm_endstop(2U)) {
                return fail(kResSignalPostDeployHigh, "homing: probe signal high after deploy");
            }
            {
                float cap_mm = mc_hk_search_max(g.mech, 2U);
                const uint32_t ov = mc_dbg_212_hm_cap_mm;
                if ((ov > 0U) && (static_cast<float>(ov) < cap_mm)) {
                    cap_mm = static_cast<float>(ov);
                }
                MoveSpec spec = {};
                float axis_r[3];
                if (!mc_hk_axis_ratio(g.mech, 2U, axis_r)) {
                    axis_r[0] = 0.0f; axis_r[1] = 0.0f; axis_r[2] = 1.0f;
                }
                for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = -axis_r[i]; }
                spec.watch = 0x4U;
                g.mv_axis = 2U;
                start_stage_move(Stage::Fast, spec, cap_mm, mc_hk_fast_feed(g.mech, 2U));
            }
            return GcodeStatus::Busy;

        case Stage::Stow:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            if (hm_endstop(2U)) {
                mc_dbg_250_hm_post_stow_hi = 1U;
                g.stage = Stage::AlarmRelease;
                mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::AlarmRelease);
                if (!mc_bltouch_start(BltouchCmd::AlarmRelease)) {
                    return fail(kResBltouchFail, "homing: bltouch alarm release start failed");
                }
                return GcodeStatus::Busy;
            }
            return begin_next_axis();

        case Stage::AlarmRelease:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            g.stage = Stage::StowAgain;
            mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::StowAgain);
            if (!mc_bltouch_start(BltouchCmd::Stow)) {
                return fail(kResBltouchFail, "homing: bltouch stow again start failed");
            }
            return GcodeStatus::Busy;

        case Stage::StowAgain:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            if (hm_endstop(2U)) {
                return fail(kResSignalPostStowHigh, "homing: probe signal high after stow");
            }
            return begin_next_axis();

        case Stage::ProbeReset:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            g.stage = Stage::ProbeRedeploy;
            mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::ProbeRedeploy);
            g.pin_out = true;
            if (!mc_bltouch_start(BltouchCmd::Deploy)) {
                return fail(kResBltouchFail, "homing: bltouch redeploy start failed");
            }
            return GcodeStatus::Busy;

        case Stage::ProbeRedeploy:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            if (mc_bltouch_pin_state() != BltouchPin::Deployed) {
                return fail(kResBltouchFail, "homing: bltouch pin not deployed after reset");
            }
            if (hm_endstop(2U)) {
                return fail(kResSignalPostResetHigh, "homing: probe signal high after reset");
            }
            {
                MoveSpec spec = {};
                float axis_r[3];
                if (!mc_hk_axis_ratio(g.mech, 2U, axis_r)) {
                    axis_r[0] = 0.0f; axis_r[1] = 0.0f; axis_r[2] = 1.0f;
                }
                for (uint8_t i = 0U; i < 3U; ++i) { spec.ratio[i] = -axis_r[i]; }
                spec.watch = 0x4U;
                g.mv_axis = 2U;
                start_stage_move(Stage::Slow, spec, mc_hk_backoff(g.mech, 2U) * 2.0f, mc_hk_slow_feed(g.mech, 2U));
            }
            return GcodeStatus::Busy;

        case Stage::Idle:
        default:
            return fail(kResUnexpected, "homing: bad stage");
    }
}

}  // namespace mc
