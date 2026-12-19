// Noise source identification tool (step 16.1).
// No ST headers are included here.
#include "noise_sweep.h"
#include "axis_move.h"
#include "print_state.h"
#include "homing.h"
#include "probe.h"
#include "error.h"
#include "motion_modes.h"
#include "hal_time.h"
#include "../config/mc_config.h"
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_700_ns_axis_req         = 0; // Writable: 1 = X, 2 = Y, 3 = Z. Prepares noise sweep (self-clears to 0)
volatile uint32_t mc_dbg_701_ns_mode             = 0; // Writable: 1 = constant speed sweep, 2 = acceleration sweep
volatile uint32_t mc_dbg_702_ns_run_next         = 0; // Writable: 1 = run next pass (self-clears to 0)
volatile uint32_t mc_dbg_703_ns_pass_idx         = 255; // Read-only: current/last pass index (0-based; 255 = none)
volatile uint32_t mc_dbg_704_ns_pass_value       = 0; // Read-only: pass value (Hz in mode 1, sps2 in mode 2)
volatile int32_t  mc_dbg_705_ns_pass_mmps_x1000 = 0; // Read-only: speed in mm/s * 1000 (mode 1 only; 0 in mode 2)
volatile uint32_t mc_dbg_706_ns_state            = 0; // Read-only: 0 idle, 1 ready, 2 running, 3 done, 4 error
volatile uint32_t mc_dbg_707_ns_total            = 0; // Read-only: total pass count
volatile uint32_t mc_dbg_708_ns_reason           = 0; // Read-only: 0 none, 1 not armed, 2 killed, 3 busy, 4 bad params, 5 start rejected, 6 interrupted mid-move
extern volatile uint32_t mc_dbg_80_mv_arm;
}

namespace mc {
namespace {

uint8_t  g_axis          = 0U;   // 0 = X, 1 = Y, 2 = Z
uint8_t  g_mode          = 0U;   // 1 = speed sweep, 2 = accel sweep
bool     g_forward       = true; // Direction of current leg
uint32_t g_leg_cnt       = 0U;   // Legs executed in current pass
uint32_t g_pass_start_ms = 0U;   // Pass start time
uint32_t g_cruise_hz     = 0U;
uint32_t g_start_hz      = 0U;
uint32_t g_accel_sps2    = 0U;

}  // namespace

void mc_noise_init() {
    g_axis                = 0U;
    g_mode                = 0U;
    g_forward             = true;
    g_leg_cnt             = 0U;
    g_pass_start_ms       = 0U;
    g_cruise_hz           = 0U;
    g_start_hz            = 0U;
    g_accel_sps2          = 0U;

    mc_dbg_700_ns_axis_req         = 0U;
    mc_dbg_701_ns_mode             = 0U;
    mc_dbg_702_ns_run_next         = 0U;
    mc_dbg_703_ns_pass_idx         = 255U;
    mc_dbg_704_ns_pass_value       = 0U;
    mc_dbg_705_ns_pass_mmps_x1000 = 0;
    mc_dbg_706_ns_state            = 0U;
    mc_dbg_707_ns_total            = 0U;
    mc_dbg_708_ns_reason           = 0U;
}

void mc_noise_poll() {
    // 1) Handle sweep preparation request
    if (mc_dbg_700_ns_axis_req != 0U) {
        const uint32_t req_axis = mc_dbg_700_ns_axis_req;
        mc_dbg_700_ns_axis_req  = 0U;
        const uint32_t mode     = mc_dbg_701_ns_mode;

        if ((req_axis < 1U) || (req_axis > 3U) || ((mode != 1U) && (mode != 2U))) {
            mc_dbg_708_ns_reason = 4U;   // Bad parameter
            mc_dbg_706_ns_state  = 4U;   // Error
            return;
        }

        uint32_t total = 0U;
        if (mode == 1U) {
            total = ((MC_NOISE_FEED_END_HZ - MC_NOISE_FEED_START_HZ) / MC_NOISE_FEED_STEP_HZ) + 1U;
        } else {
            total = ((MC_NOISE_ACCEL_END_SPS2 - MC_NOISE_ACCEL_START_SPS2) / MC_NOISE_ACCEL_STEP_SPS2) + 1U;
        }

        g_axis                = static_cast<uint8_t>(req_axis - 1U);
        g_mode                = static_cast<uint8_t>(mode);
        mc_dbg_706_ns_state   = 1U;   // Ready
        mc_dbg_703_ns_pass_idx = 255U;
        mc_dbg_707_ns_total   = total;
        mc_dbg_708_ns_reason  = 0U;
    }

    // 2) Handle pass execution (running state)
    if (mc_dbg_706_ns_state == 2U) {
        if ((mc_dbg_80_mv_arm != 1U) || mc_is_killed()) {
            mc_axis_move_abort();
            mc_dbg_706_ns_state = 4U;
            mc_dbg_708_ns_reason = 6U;   // Interrupted mid-sweep
            return;
        }

        if (mc_axis_move_busy()) {
            return;   // Leg in motion
        }

        const MoveState st = mc_axis_move_state();
        if ((st == MoveState::Aborted) || (st == MoveState::Refused)) {
            mc_dbg_706_ns_state = 4U;
            mc_dbg_708_ns_reason = 6U;   // Interrupted mid-sweep
            return;
        }

        g_leg_cnt++;

        bool pass_complete = false;
        if (g_mode == 1U) {
            const bool time_up   = mc_time_elapsed_ms(g_pass_start_ms, MC_NOISE_PASS_MIN_MS);
            const bool even_legs = ((g_leg_cnt % 2U) == 0U);
            if (time_up && even_legs) {
                pass_complete = true;
            }
        } else {
            if (g_leg_cnt >= MC_NOISE_ACCEL_LEGS) {
                pass_complete = true;
            }
        }

        if (pass_complete) {
            if ((mc_dbg_703_ns_pass_idx + 1U) >= mc_dbg_707_ns_total) {
                mc_dbg_706_ns_state = 3U;   // All passes done
            } else {
                mc_dbg_706_ns_state = 1U;   // Ready for next pass
            }
            return;
        }

        // Start next leg of current pass
        g_forward = !g_forward;
        const StepAxis axis = static_cast<StepAxis>(g_axis);
        if (!mc_axis_move_start_ramp(axis, g_forward, MC_NOISE_LEG_STEPS, g_start_hz, g_cruise_hz, g_accel_sps2)) {
            mc_dbg_706_ns_state = 4U;
            mc_dbg_708_ns_reason = 5U;   // Start failed
            return;
        }
        return;
    }

    // 3) Handle trigger next pass request
    if (mc_dbg_702_ns_run_next != 0U) {
        mc_dbg_702_ns_run_next = 0U;

        if ((mc_dbg_706_ns_state != 1U) && (mc_dbg_706_ns_state != 2U)) {
            mc_dbg_708_ns_reason = 4U;
            mc_dbg_706_ns_state  = 4U;
            return;
        }

        if (mc_dbg_80_mv_arm != 1U) {
            mc_dbg_708_ns_reason = 1U;   // Not armed
            mc_dbg_706_ns_state  = 4U;
            return;
        }

        if (mc_is_killed()) {
            mc_dbg_708_ns_reason = 2U;   // Killed
            mc_dbg_706_ns_state  = 4U;
            return;
        }

        if (mc_axis_move_busy() || mc_homing_busy() || mc_probe_busy() || mc_print_active()) {
            mc_dbg_708_ns_reason = 3U;   // Busy
            mc_dbg_706_ns_state  = 4U;
            return;
        }

        if ((g_axis > 2U) || ((g_mode != 1U) && (g_mode != 2U))) {
            mc_dbg_708_ns_reason = 4U;   // Bad parameters
            mc_dbg_706_ns_state  = 4U;
            return;
        }

        const uint32_t next_idx = (mc_dbg_703_ns_pass_idx == 255U) ? 0U : (mc_dbg_703_ns_pass_idx + 1U);
        if (next_idx >= mc_dbg_707_ns_total) {
            mc_dbg_706_ns_state = 3U;   // Done
            return;
        }

        if (g_mode == 1U) {
            uint32_t pass_hz = MC_NOISE_FEED_START_HZ + (next_idx * MC_NOISE_FEED_STEP_HZ);
            if (pass_hz > MC_NOISE_FEED_END_HZ) { pass_hz = MC_NOISE_FEED_END_HZ; }
            g_cruise_hz = pass_hz;
            if (g_cruise_hz > kAxisMoveMaxRateHz) { g_cruise_hz = kAxisMoveMaxRateHz; }
            g_start_hz = MC_NOISE_START_HZ;
            if (g_start_hz > g_cruise_hz) { g_start_hz = g_cruise_hz; }
            g_accel_sps2 = MC_NOISE_FEED_ACCEL_SPS2;
            mc_dbg_704_ns_pass_value = pass_hz;

            const float spmm = mc_mode_spmm_get(g_axis);
            mc_dbg_705_ns_pass_mmps_x1000 = (spmm > 0.0f) ? lroundf((static_cast<float>(pass_hz) / spmm) * 1000.0f) : 0;
        } else {
            uint32_t accel_sps2 = MC_NOISE_ACCEL_START_SPS2 + (next_idx * MC_NOISE_ACCEL_STEP_SPS2);
            if (accel_sps2 > MC_NOISE_ACCEL_END_SPS2) { accel_sps2 = MC_NOISE_ACCEL_END_SPS2; }
            g_accel_sps2 = accel_sps2;
            if (g_accel_sps2 > kAxisAccelMaxSps2) { g_accel_sps2 = kAxisAccelMaxSps2; }
            g_cruise_hz = MC_NOISE_ACCEL_CRUISE_HZ;
            if (g_cruise_hz > kAxisMoveMaxRateHz) { g_cruise_hz = kAxisMoveMaxRateHz; }
            g_start_hz = MC_NOISE_START_HZ;
            if (g_start_hz > g_cruise_hz) { g_start_hz = g_cruise_hz; }
            mc_dbg_704_ns_pass_value = accel_sps2;
            mc_dbg_705_ns_pass_mmps_x1000 = 0;
        }

        mc_dbg_703_ns_pass_idx = next_idx;
        g_forward              = true;
        g_leg_cnt              = 0U;
        g_pass_start_ms        = mc_millis();

        const StepAxis axis = static_cast<StepAxis>(g_axis);
        if (!mc_axis_move_start_ramp(axis, g_forward, MC_NOISE_LEG_STEPS, g_start_hz, g_cruise_hz, g_accel_sps2)) {
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 5U;   // Start failed
            return;
        }
        mc_dbg_706_ns_state = 2U;   // Running
    }
}

}  // namespace mc
