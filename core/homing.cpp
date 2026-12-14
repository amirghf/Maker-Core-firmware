// Homing (step 6.3 and 6.7): Two-stage G28 for X and Y, and Z safe homing with BLTouch.
// X and Y: (back off if endstop triggered) -> fast to endstop -> back off -> slow to endstop -> position = zero.
// Z: check X and Y homed -> check safe point limits (100, 60) -> move X then Y to safe point -> deploy probe -> fast -> back off -> reset probe (AlarmRelease) -> deploy again -> slow -> position = -Z offset -> stow pin.
#include "homing.h"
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
#include <math.h>
#include <stdlib.h>

// Debug variables; visible in CubeIDE via Live Expressions. Numbers are permanent.
extern "C" {
volatile uint32_t mc_dbg_206_hm_state        = 0;    // Read-only: G28 state (0 Idle, 1 Working, 2 Done, 3 Error)
volatile uint32_t mc_dbg_207_hm_axis         = 255;  // Read-only: currently homed axis (0 X, 1 Y, 2 Z, 255 none)
volatile uint32_t mc_dbg_208_hm_stage        = 0;    // Read-only: stage (0 None, 1 WaitIdle, 2 Release, 3 Fast, 4 BackOff, 5 Slow, 6 SafeX, 7 SafeY, 8 Deploy, 9 Stow, 10 AlarmRelease, 11 StowAgain, 12 ProbeReset, 13 ProbeRedeploy, 14 PreRelease, 15 PreStow, 16 ZLift)
volatile uint32_t mc_dbg_209_hm_result       = 0;    // Read-only: last G28 result (0 none, 1 success, 2 kill or not armed, 3 driver enable failed, 4 endstop stuck, 5 endstop not found, 6 queue refused, 7 unexpected stop, 8 needs X and Y homed, 9 safe point out of bounds, 10 BLTouch error, 11 signal high before Deploy, 12 signal high after Deploy, 13 signal high after Stow, 14 signal high after reset and redeploy)
volatile uint32_t mc_dbg_210_hm_homed_mask   = 0;    // Read-only: homed axes mask (bit 0 X, 1 Y, 2 Z)
volatile uint32_t mc_dbg_211_hm_runs         = 0;    // Read-only: count of G28s completed successfully
volatile uint32_t mc_dbg_212_hm_cap_mm       = 0;    // Read-write: fast search max distance cap (mm). 0 = default
volatile uint32_t mc_dbg_213_hm_fast_um      = 0;    // Read-only: distance traveled in last fast stage (micrometers)
volatile uint32_t mc_dbg_214_hm_slow_um      = 0;    // Read-only: distance traveled in last slow stage (micrometers)
volatile int32_t  mc_dbg_249_hm_z_set_um    = 0;    // Read-only: Z position set after last successful Z homing (micrometers)
volatile uint32_t mc_dbg_250_hm_post_stow_hi = 0;   // Read-only: 1 means probe signal was still HIGH after first Stow in last Z homing
volatile uint32_t mc_dbg_251_hm_reset_cnt    = 0;    // Read-only: probe reset count (AlarmRelease after trigger) in last G28 (should be 1 for correct G28 Z)
volatile uint32_t mc_dbg_447_hm_prerel_cnt   = 0;    // Read-only: number of times AlarmRelease and Stow sequence started before Z homing (since power-on) (step 6.7)
volatile uint32_t mc_dbg_449_hm_alarm_seen   = 0;    // Read-only: 1 = in last Z homing, probe signal was seen HIGH before reset (alarm or triggered), 0 = LOW (step 6.7)
volatile uint32_t mc_dbg_450_hm_zlift_um      = 0;    // Read-only: Z lift amount before last homing, in micrometers (0 = did not lift) (step 6.3)
volatile uint32_t mc_dbg_498_hm_zlift_skip_cnt = 0;   // Read-only: number of times G28 skipped Z lift because Z had already lifted (step 6.3 and 6.7)
volatile uint32_t mc_dbg_499_hm_zlift_known    = 0;   // Read-only: 1 = board knows Z has lifted, 0 = unknown (step 6.3 and 6.7)

extern volatile uint32_t mc_dbg_80_mv_arm;
extern volatile uint32_t mc_dbg_112_mq_run;
}

namespace mc {
namespace {

bool  g_z_lift_done   = false;
float g_z_lift_ref_mm = 0.0f;

// Fast search max distance cap (mm): X, Y, Z (from config/mc_config.h)
constexpr float kHomeMaxMm[3]     = { MC_HOME_MAX_X_MM, MC_HOME_MAX_Y_MM, MC_HOME_MAX_Z_MM };
// Fast stage feedrate (mm/s) (from config/mc_config.h)
constexpr float kHomeFastMmS[3]   = { MC_HOME_FAST_X_MM_S, MC_HOME_FAST_Y_MM_S, MC_HOME_FAST_Z_MM_S };
// Slow and back-off stage feedrate (mm/s) (from config/mc_config.h)
constexpr float kHomeSlowMmS[3]   = { MC_HOME_SLOW_X_MM_S, MC_HOME_SLOW_Y_MM_S, MC_HOME_SLOW_Z_MM_S };
// Back-off distance (mm) (from config/mc_config.h)
constexpr float kHomeBackoffMm[3] = { MC_HOME_BACKOFF_X_MM, MC_HOME_BACKOFF_Y_MM, MC_HOME_BACKOFF_Z_MM };

// Z homing safe point (mm) (from config/mc_config.h)
constexpr float kSafeHomeXMm      = MC_SAFE_HOME_X_MM;
constexpr float kSafeHomeYMm      = MC_SAFE_HOME_Y_MM;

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
    ProbeReset    = 12,   // After probe trigger and back-off: AlarmRelease command
    ProbeRedeploy = 13,   // After reset: redeploy, check signal, start slow stage
    PreRelease    = 14,   // Alarm reset before starting Z homing (step 6.7 and 6.6)
    PreStow       = 15,   // Stow pin after PreRelease and before Deploy (step 6.7 and 6.6)
    ZLift         = 16    // Lift Z at start of G28 before moving other axes (step 6.3 and 6.7)
};

constexpr uint32_t kStateIdle  = 0U;
constexpr uint32_t kStateBusy  = 1U;
constexpr uint32_t kStateDone  = 2U;
constexpr uint32_t kStateError = 3U;

constexpr uint32_t kResOk                     = 1U;
constexpr uint32_t kResNotArmed               = 2U;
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

struct Ctx {
    Stage    stage;
    uint8_t  sel_mask;      // Selected axes (bit 0 X, 1 Y, 2 Z)
    uint8_t  axis;          // Primary homing axis (0 X, 1 Y, 2 Z, 255 none)
    uint8_t  mv_axis;       // Axis currently issuing steps for
    bool     forward;       // Current stage direction (true = positive)
    uint32_t total_steps;   // Total steps of current stage
    uint32_t queued_steps;  // Steps queued so far
    uint32_t hit_seq;       // Endstop hit counter at start of stage
    float    feed_mm_s;     // Current stage feedrate
    int32_t  start_steps;   // Actual axis steps at start of stage (for distance calculation)
    float    target_safe;   // Safe point move target
    bool     pin_out;       // Is BLTouch pin deployed?
};

Ctx     g       = {};
uint8_t g_homed = 0U;   // Homed axes mask

uint32_t clamp_u32(long v, uint32_t lo, uint32_t hi) {
    if (v < static_cast<long>(lo)) { return lo; }
    if (v > static_cast<long>(hi)) { return hi; }
    return static_cast<uint32_t>(v);
}

uint32_t mm_to_steps(uint8_t axis, float mm) {
    return clamp_u32(lroundf(mm * mc_mode_spmm_get(axis)), 1U, 100000000U);
}

uint32_t travelled_um(uint8_t axis) {
    const int32_t d  = mc_axis_position_steps(static_cast<StepAxis>(axis)) - g.start_steps;
    const float   mm = static_cast<float>(labs(d)) / mc_mode_spmm_get(axis);
    return static_cast<uint32_t>(lroundf(mm * 1000.0f));
}

// Pushes single-axis blocks to queue (uses g.mv_axis).
bool push_blocks() {
    const uint8_t a    = g.mv_axis;
    const float   spmm = mc_mode_spmm_get(a);

    float feed = g.feed_mm_s;
    const float vmax = mc_mlim_feed_get(a);
    if (feed > vmax) { feed = vmax; }

    const uint32_t cruise = clamp_u32(lroundf(feed * spmm), 1U, kAxisMoveMaxRateHz);
    uint32_t start = clamp_u32(lroundf(mc_mlim_minfeed_get() * spmm), kStepTimerMinHz, cruise);
    if (start > cruise) { start = cruise; }
    const uint32_t accel = clamp_u32(lroundf(mc_mlim_acc_get(a) * spmm), kAxisAccelMinSps2, kAxisAccelMaxSps2);

    while ((g.queued_steps < g.total_steps) && (mc_plan_count() < (kPlanQueueSize - 1U))) {
        uint32_t n = g.total_steps - g.queued_steps;
        if (n > kAxisMoveMaxSteps) { n = kAxisMoveMaxSteps; }

        MotionBlock b = {};
        b.steps[a]   = n;
        b.start_hz   = start;
        b.cruise_hz  = cruise;
        b.accel_sps2 = accel;
        b.dir_mask   = g.forward ? static_cast<uint8_t>(1U << a) : 0U;

        if (!mc_mq_push(b)) { return false; }
        mc_dbg_112_mq_run = 1U;
        g.queued_steps += n;
    }
    return true;
}

void start_move_axis(Stage s, uint8_t axis, bool forward, uint32_t steps, float feed_mm_s) {
    g.stage        = s;
    g.mv_axis      = axis;
    g.forward      = forward;
    g.total_steps  = steps;
    g.queued_steps = 0U;
    g.feed_mm_s    = feed_mm_s;
    g.hit_seq      = mc_stepgen_endstop_hits();
    g.start_steps  = mc_axis_position_steps(static_cast<StepAxis>(axis));
    mc_dbg_208_hm_stage = static_cast<uint32_t>(s);
}

void start_move(Stage s, bool forward, uint32_t steps, float feed_mm_s) {
    start_move_axis(s, g.axis, forward, steps, feed_mm_s);
}

GcodeStatus fail(uint32_t code, const char* text) {
    mc_mq_clear();
    mc_eguard_resync();
    if (g.pin_out) {
        g.pin_out = false;
        (void)mc_bltouch_start(BltouchCmd::Stow);
    }
    if (g.axis < 3U) {
        g_homed = static_cast<uint8_t>(g_homed & ~(1U << g.axis));
    }
    g.stage = Stage::Idle;
    mc_dbg_208_hm_stage  = 0U;
    mc_dbg_206_hm_state  = kStateError;
    mc_dbg_209_hm_result = code;
    mc_log_value(LogLevel::Error, text, code);
    mc_alert_raise_id(AlertId::HomingFailed, text, code);
    return GcodeStatus::Error;
}

// Start Z homing sequence with BLTouch (step 6.7 and 6.6): record signal, first AlarmRelease, then Stow, then check signal and Deploy.
GcodeStatus start_z_bltouch() {
    if (!mc_motor_enable(StepAxis::Z, true)) {
        return fail(kResDriver, "homing: driver enable failed");
    }
    mc_dbg_449_hm_alarm_seen = mc_endstop_triggered(2U) ? 1U : 0U;
    g.pin_out = true;
    g.stage = Stage::PreRelease;
    mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::PreRelease);
    mc_dbg_447_hm_prerel_cnt = mc_dbg_447_hm_prerel_cnt + 1U;
    if (!mc_bltouch_start(BltouchCmd::AlarmRelease)) {
        return fail(kResBltouchFail, "homing: bltouch pre-release start failed");
    }
    return GcodeStatus::Busy;
}

// Deploy stage after PreStow completes (step 6.7 and 6.6): check probe signal, then send Deploy command.
GcodeStatus start_z_deploy() {
    if (mc_endstop_triggered(2U)) {
        return fail(kResSignalPreDeployHigh, "homing: probe signal high before deploy");
    }
    if (!mc_motor_enable(StepAxis::Z, true)) {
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

// After probe trigger and Z back-off: probe signal is still HIGH (BLTouch in alarm state), sends reset command (AlarmRelease).
GcodeStatus start_z_probe_reset() {
    g.stage = Stage::ProbeReset;
    mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::ProbeReset);
    mc_dbg_251_hm_reset_cnt = mc_dbg_251_hm_reset_cnt + 1U;
    if (!mc_bltouch_start(BltouchCmd::AlarmRelease)) {
        return fail(kResBltouchFail, "homing: bltouch probe reset start failed");
    }
    return GcodeStatus::Busy;
}

GcodeStatus begin_next_axis() {
    uint8_t next = (g.axis == 0xFFU) ? 0U : static_cast<uint8_t>(g.axis + 1U);
    while ((next < 3U) && (((g.sel_mask >> next) & 1U) == 0U)) {
        ++next;
    }

    if (next >= 3U) {
        g.axis    = 0xFFU;
        g.mv_axis = 0xFFU;
        g.stage   = Stage::Idle;
        mc_dbg_208_hm_stage  = 0U;
        mc_dbg_206_hm_state  = kStateDone;
        mc_dbg_209_hm_result = kResOk;
        mc_dbg_211_hm_runs   = mc_dbg_211_hm_runs + 1U;

#if (MC_MESH_REENABLE_AFTER_G28 == 0)
        mc_mesh_enabled_set(false);
#endif
#if (MC_BABY_RESET_ON_HOME == 1)
        mc_zcomp_baby_reset();
#endif
        return GcodeStatus::Done;
    }

    g.axis    = next;
    g.mv_axis = next;
    g_homed   = static_cast<uint8_t>(g_homed & ~(1U << next));

    if (next < 2U) {
        // X or Y
        if (!mc_motor_enable(static_cast<StepAxis>(next), true)) {
            return fail(kResDriver, "homing: driver enable failed");
        }
        if (mc_endstop_triggered(next)) {
            start_move(Stage::Release, true, mm_to_steps(next, kHomeBackoffMm[next]), kHomeSlowMmS[next]);
        } else {
            float cap_mm = kHomeMaxMm[next];
            const uint32_t ov = mc_dbg_212_hm_cap_mm;
            if ((ov > 0U) && (static_cast<float>(ov) < cap_mm)) {
                cap_mm = static_cast<float>(ov);
            }
            start_move(Stage::Fast, false, mm_to_steps(next, cap_mm), kHomeFastMmS[next]);
        }
        return GcodeStatus::Busy;
    }

    // Z: Move to safe point (first X then Y)
    const float cur_x = mc_position_get(0U);
    if (fabsf(kSafeHomeXMm - cur_x) >= 0.01f) {
        if (!mc_motor_enable(StepAxis::X, true)) {
            return fail(kResDriver, "homing: driver enable failed");
        }
        const bool  fwd  = (kSafeHomeXMm > cur_x);
        const float dist = fabsf(kSafeHomeXMm - cur_x);
        g.target_safe    = kSafeHomeXMm;
        start_move_axis(Stage::SafeX, 0U, fwd, mm_to_steps(0U, dist), kHomeFastMmS[0U]);
        return GcodeStatus::Busy;
    }

    const float cur_y = mc_position_get(1U);
    if (fabsf(kSafeHomeYMm - cur_y) >= 0.01f) {
        if (!mc_motor_enable(StepAxis::Y, true)) {
            return fail(kResDriver, "homing: driver enable failed");
        }
        const bool  fwd  = (kSafeHomeYMm > cur_y);
        const float dist = fabsf(kSafeHomeYMm - cur_y);
        g.target_safe    = kSafeHomeYMm;
        start_move_axis(Stage::SafeY, 1U, fwd, mm_to_steps(1U, dist), kHomeFastMmS[1U]);
        return GcodeStatus::Busy;
    }

    return start_z_bltouch();
}

GcodeStatus step_move() {
    const uint8_t a = g.mv_axis;

    if (mc_is_killed() || (mc_dbg_80_mv_arm != 1U)) {
        return fail(kResNotArmed, "homing: kill or arm off");
    }

    const bool busy_before = mc_mq_busy();
    mc_eguard_poll();
    const bool hit      = (mc_stepgen_endstop_hits() != g.hit_seq);
    const bool approach = (g.stage == Stage::Fast) || (g.stage == Stage::Slow);

    if (hit) {
        if (mc_mq_busy()) { return GcodeStatus::Busy; }
        if (!approach) {
            return fail(kResUnexpected, "homing: stop while backing off or moving to safe point");
        }
        if ((mc_stepgen_endstop_last_mask() & (1U << a)) == 0U) {
            return fail(kResUnexpected, "homing: wrong endstop");
        }
        const uint32_t um = travelled_um(a);
        if (g.stage == Stage::Fast) {
            mc_dbg_213_hm_fast_um = um;
            start_move(Stage::BackOff, true, mm_to_steps(a, kHomeBackoffMm[a]), kHomeSlowMmS[a]);
            return GcodeStatus::Busy;
        }

        // Slow stage completed
        mc_dbg_214_hm_slow_um = um;
        if (a < 2U) {
            mc_position_set(a, 0.0f);
            g_homed = static_cast<uint8_t>(g_homed | (1U << a));
            mc_eguard_snapshot();
            return begin_next_axis();
        }

        // Z slow completed: Z position = -Z offset
        const float z_set = -mc_probe_offset_get(2U);
        mc_position_set(2U, z_set);
        g_homed = static_cast<uint8_t>(g_homed | (1U << 2U));
        mc_eguard_snapshot();
        mc_dbg_249_hm_z_set_um = static_cast<int32_t>(lroundf(z_set * 1000.0f));

        g.stage   = Stage::Stow;
        mc_dbg_208_hm_stage = static_cast<uint32_t>(Stage::Stow);
        g.pin_out = false;
        if (!mc_bltouch_start(BltouchCmd::Stow)) {
            return fail(kResBltouchFail, "homing: bltouch stow start failed");
        }
        return GcodeStatus::Busy;
    }

    if (g.queued_steps < g.total_steps) {
        if (!push_blocks()) {
            return fail(kResQueue, "homing: queue refused");
        }
        return GcodeStatus::Busy;
    }

    if (busy_before) { return GcodeStatus::Busy; }

    // All steps completed without hitting endstop
    if (approach) {
        return fail(kResNotFound, "homing: endstop not found");
    }

    if (g.stage == Stage::SafeX) {
        mc_position_set(0U, g.target_safe);
        mc_eguard_snapshot();

        const float cur_y = mc_position_get(1U);
        if (fabsf(kSafeHomeYMm - cur_y) >= 0.01f) {
            if (!mc_motor_enable(StepAxis::Y, true)) {
                return fail(kResDriver, "homing: driver enable failed");
            }
            const bool  fwd  = (kSafeHomeYMm > cur_y);
            const float dist = fabsf(kSafeHomeYMm - cur_y);
            g.target_safe    = kSafeHomeYMm;
            start_move_axis(Stage::SafeY, 1U, fwd, mm_to_steps(1U, dist), kHomeFastMmS[1U]);
            return GcodeStatus::Busy;
        }
        return start_z_bltouch();
    }

    if (g.stage == Stage::SafeY) {
        mc_position_set(1U, g.target_safe);
        mc_eguard_snapshot();
        return start_z_bltouch();
    }

    if (g.stage == Stage::ZLift) {
        if ((g_homed & 0x4U) != 0U) {
            mc_position_set(2U, g.target_safe);
        } else {
            g_z_lift_done = true;
            g_z_lift_ref_mm = mc_position_get(2U);
        }
        mc_eguard_snapshot();
        return begin_next_axis();
    }

    // Z after back-off: probe signal is still HIGH. Reset probe first, not stuck error.
    if ((g.stage == Stage::BackOff) && (a == 2U)) {
        return start_z_probe_reset();
    }

    if (mc_endstop_triggered(a)) {
        return fail(kResStuck, "homing: endstop stuck");
    }

    if (g.stage == Stage::Release) {
        float cap_mm = kHomeMaxMm[a];
        const uint32_t ov = mc_dbg_212_hm_cap_mm;
        if ((ov > 0U) && (static_cast<float>(ov) < cap_mm)) {
            cap_mm = static_cast<float>(ov);
        }
        start_move(Stage::Fast, false, mm_to_steps(a, cap_mm), kHomeFastMmS[a]);
    } else {
        // Back-off completed: slow stage
        start_move(Stage::Slow, false, mm_to_steps(a, kHomeBackoffMm[a] * 2.0f), kHomeSlowMmS[a]);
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

        uint8_t sel = 0U;
        if (mc_gcode_has(cmd, 'X')) { sel = static_cast<uint8_t>(sel | 0x1U); }
        if (mc_gcode_has(cmd, 'Y')) { sel = static_cast<uint8_t>(sel | 0x2U); }
        if (mc_gcode_has(cmd, 'Z')) { sel = static_cast<uint8_t>(sel | 0x4U); }
        if (sel == 0U) { sel = 0x7U; }   // No parameter: all three axes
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

    mc_eguard_poll();

    switch (g.stage) {
        case Stage::WaitIdle:
            if (mc_mq_busy()) { return GcodeStatus::Busy; }
            if (mc_is_killed() || (mc_dbg_80_mv_arm != 1U)) {
                return fail(kResNotArmed, "homing: kill or arm off");
            }
            if ((g.sel_mask & 0x4U) != 0U) {
                // If Z selected: condition A (X and Y homed) and condition B (safe point within limits)
                if (((g_homed | g.sel_mask) & 0x3U) != 0x3U) {
                    return fail(kResZNeedsXYHomed, "homing: z needs x y homed");
                }
                if (!mc_softlimit_allows(0U, kSafeHomeXMm) || !mc_softlimit_allows(1U, kSafeHomeYMm)) {
                    return fail(kResSafePointOutOfBounds, "homing: safe point outside soft limits");
                }
                // Step 10.9 and 10.13: check probe safe point before Z homing and raise warning
                if (!mc_probe_point_ok(kSafeHomeXMm, kSafeHomeYMm)) {
                    const float pr_x = kSafeHomeXMm + mc_probe_offset_get(0U);
                    const float pr_y = kSafeHomeYMm + mc_probe_offset_get(1U);
                    mc_probe_note_unsafe_refused(pr_x, pr_y);
                    mc_alert_raise(AlertLevel::Warning, "PROBE POINT OUTSIDE SAFE AREA", "CHECK M851 PROBE OFFSET AND POSITION");
                    return fail(kResUnsafeProbePoint, "homing: safe probe point outside safe area");
                }
            }
            mc_eguard_snapshot();   // Queue is empty

            // Correction step 6.3 and 6.7: lift Z before starting homing for any axis (ZLift)
            {
                float lift_mm = 0.0f;
                if ((g_homed & 0x4U) == 0U) {
                    // Unhomed Z: MC_HOME_Z_LIFT_MM (20 mm) relative upwards, only if not previously lifted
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
                    // Homed Z: at least MC_HOME_Z_LIFT_MM (20 mm) absolute, capped at Z soft limit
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
                    if (!mc_motor_enable(StepAxis::Z, true)) {
                        return fail(kResDriver, "homing: driver enable failed");
                    }
                    mc_dbg_450_hm_zlift_um = static_cast<uint32_t>(lroundf(lift_mm * 1000.0f));
                    start_move_axis(Stage::ZLift, 2U, true, mm_to_steps(2U, lift_mm), MC_HOME_Z_LIFT_MM_S);
                    return GcodeStatus::Busy;
                } else {
                    mc_dbg_450_hm_zlift_um = 0U;
                }
            }
            return begin_next_axis();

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
            if (mc_endstop_triggered(2U)) {
                return fail(kResSignalPostDeployHigh, "homing: probe signal high after deploy");
            }
            {
                float cap_mm = kHomeMaxMm[2U];
                const uint32_t ov = mc_dbg_212_hm_cap_mm;
                if ((ov > 0U) && (static_cast<float>(ov) < cap_mm)) {
                    cap_mm = static_cast<float>(ov);
                }
                g.mv_axis = 2U;
                start_move(Stage::Fast, false, mm_to_steps(2U, cap_mm), kHomeFastMmS[2U]);
            }
            return GcodeStatus::Busy;

        case Stage::Stow:
            if (mc_bltouch_busy()) { return GcodeStatus::Busy; }
            if (mc_endstop_triggered(2U)) {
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
            if (mc_endstop_triggered(2U)) {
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
            if (mc_endstop_triggered(2U)) {
                return fail(kResSignalPostResetHigh, "homing: probe signal high after reset");
            }
            g.mv_axis = 2U;
            start_move(Stage::Slow, false, mm_to_steps(2U, kHomeBackoffMm[2U] * 2.0f), kHomeSlowMmS[2U]);
            return GcodeStatus::Busy;

        case Stage::Idle:
        default:
            return fail(kResUnexpected, "homing: bad stage");
    }
}

}  // namespace mc
