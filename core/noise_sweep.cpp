// Noise source sweep tool for acoustic measurement (step 16.1). No ST headers included here.
#include "noise_sweep.h"
#include "axis_move.h"
#include "print_state.h"
#include "homing.h"
#include "probe.h"
#include "error.h"
#include "motion_modes.h"
#include "hal_time.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_700_ns_axis_req        = 0;
volatile uint32_t mc_dbg_701_ns_mode            = 0;
volatile uint32_t mc_dbg_702_ns_run_next        = 0;
volatile uint32_t mc_dbg_703_ns_pass_idx        = 255;
volatile uint32_t mc_dbg_704_ns_pass_value      = 0;
volatile int32_t  mc_dbg_705_ns_pass_mmps_x1000 = 0;
volatile uint32_t mc_dbg_706_ns_state           = 0;
volatile uint32_t mc_dbg_707_ns_total           = 0;
volatile uint32_t mc_dbg_708_ns_reason          = 0;

extern volatile uint32_t mc_dbg_80_mv_arm;
}

namespace mc {

static_assert(MC_NOISE_LEG_STEPS <= kAxisMoveMaxSteps, "MC_NOISE_LEG_STEPS must be <= kAxisMoveMaxSteps");
static_assert(MC_NOISE_FEED_END_HZ <= kAxisMoveMaxRateHz, "MC_NOISE_FEED_END_HZ must be <= kAxisMoveMaxRateHz");
static_assert(MC_NOISE_ACCEL_END_SPS2 <= kAxisAccelMaxSps2, "MC_NOISE_ACCEL_END_SPS2 must be <= kAxisAccelMaxSps2");
static_assert((MC_NOISE_ACCEL_LEGS % 2U) == 0U, "MC_NOISE_ACCEL_LEGS must be an even number");
static_assert(MC_NOISE_FEED_START_HZ <= MC_NOISE_FEED_END_HZ, "MC_NOISE_FEED_START_HZ must be <= MC_NOISE_FEED_END_HZ");
static_assert(MC_NOISE_ACCEL_START_SPS2 <= MC_NOISE_ACCEL_END_SPS2, "MC_NOISE_ACCEL_START_SPS2 must be <= MC_NOISE_ACCEL_END_SPS2");

namespace {

uint8_t  g_axis_idx       = 0U;   // 0=X, 1=Y, 2=Z
uint8_t  g_mode           = 0U;   // 1=feedrate, 2=accel
bool     g_forward        = true;
uint32_t g_leg_count      = 0U;
uint32_t g_pass_start_ms  = 0U;

void reset_sweep_state() {
    g_axis_idx      = 0U;
    g_mode          = 0U;
    g_forward       = true;
    g_leg_count     = 0U;
    g_pass_start_ms = 0U;
}

bool is_other_busy() {
    return mc_axis_move_busy() || mc_homing_busy() || mc_probe_busy() || mc_print_active();
}

}  // namespace

void mc_noise_init() {
    mc_dbg_700_ns_axis_req        = 0U;
    mc_dbg_701_ns_mode            = 0U;
    mc_dbg_702_ns_run_next        = 0U;
    mc_dbg_703_ns_pass_idx        = 255U;
    mc_dbg_704_ns_pass_value      = 0U;
    mc_dbg_705_ns_pass_mmps_x1000 = 0;
    mc_dbg_706_ns_state           = 0U;
    mc_dbg_707_ns_total           = 0U;
    mc_dbg_708_ns_reason          = 0U;
    reset_sweep_state();
}

void mc_noise_poll() {
    // 1) Handle preparation request
    if (mc_dbg_700_ns_axis_req != 0U) {
        const uint32_t axis_req = mc_dbg_700_ns_axis_req;
        const uint32_t mode_req = mc_dbg_701_ns_mode;
        mc_dbg_700_ns_axis_req  = 0U;

        if ((axis_req < 1U) || (axis_req > 3U) || ((mode_req != 1U) && (mode_req != 2U))) {
            mc_dbg_706_ns_state  = 4U;   // Error
            mc_dbg_708_ns_reason = 4U;   // Invalid parameter
            return;
        }

        g_axis_idx      = static_cast<uint8_t>(axis_req - 1U);
        g_mode          = static_cast<uint8_t>(mode_req);
        g_forward       = true;
        g_leg_count     = 0U;
        g_pass_start_ms = 0U;

        mc_dbg_703_ns_pass_idx        = 255U;
        mc_dbg_704_ns_pass_value      = 0U;
        mc_dbg_705_ns_pass_mmps_x1000 = 0;
        mc_dbg_708_ns_reason          = 0U;

        if (g_mode == 1U) {
            mc_dbg_707_ns_total = ((MC_NOISE_FEED_END_HZ - MC_NOISE_FEED_START_HZ) / MC_NOISE_FEED_STEP_HZ) + 1U;
        } else {
            mc_dbg_707_ns_total = ((MC_NOISE_ACCEL_END_SPS2 - MC_NOISE_ACCEL_START_SPS2) / MC_NOISE_ACCEL_STEP_SPS2) + 1U;
        }

        mc_dbg_706_ns_state = 1U;   // Ready
        return;
    }

    // 2) Handle request to run next pass
    if (mc_dbg_702_ns_run_next == 1U) {
        mc_dbg_702_ns_run_next = 0U;

        if (mc_dbg_706_ns_state != 1U) {
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 4U;
            return;
        }

        // Validate pre-conditions before starting pass
        if (mc_dbg_80_mv_arm != 1U) {
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 1U;   // Not armed
            return;
        }
        if (mc_is_killed()) {
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 2U;   // Killed
            return;
        }
        if (is_other_busy()) {
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 3U;   // Busy
            return;
        }

        const uint32_t next_idx = (mc_dbg_703_ns_pass_idx == 255U) ? 0U : (mc_dbg_703_ns_pass_idx + 1U);
        if (next_idx >= mc_dbg_707_ns_total) {
            mc_dbg_706_ns_state = 3U;   // Done (all passes complete)
            return;
        }

        mc_dbg_703_ns_pass_idx = next_idx;

        uint32_t pass_val = 0U;
        if (g_mode == 1U) {
            pass_val = MC_NOISE_FEED_START_HZ + (next_idx * MC_NOISE_FEED_STEP_HZ);
            const float spmm = mc_mode_spmm_get(g_axis_idx);
            const float mmps = (spmm > 0.0f) ? (static_cast<float>(pass_val) / spmm) : 0.0f;
            mc_dbg_705_ns_pass_mmps_x1000 = static_cast<int32_t>(mmps * 1000.0f + 0.5f);
        } else {
            pass_val = MC_NOISE_ACCEL_START_SPS2 + (next_idx * MC_NOISE_ACCEL_STEP_SPS2);
            mc_dbg_705_ns_pass_mmps_x1000 = 0;
        }
        mc_dbg_704_ns_pass_value = pass_val;

        g_forward       = true;
        g_leg_count     = 0U;
        g_pass_start_ms = mc_millis();

        const uint32_t cruise_hz  = (g_mode == 1U) ? pass_val : MC_NOISE_ACCEL_CRUISE_HZ;
        const uint32_t start_hz   = (MC_NOISE_START_HZ < cruise_hz) ? MC_NOISE_START_HZ : cruise_hz;
        const uint32_t accel_sps2 = (g_mode == 1U) ? MC_NOISE_FEED_ACCEL_SPS2 : pass_val;

        const StepAxis sa = static_cast<StepAxis>(g_axis_idx);
        if (!mc_axis_move_start_ramp(sa, g_forward, MC_NOISE_LEG_STEPS, start_hz, cruise_hz, accel_sps2)) {
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 5U;   // Start failed
            return;
        }

        g_leg_count         = 1U;
        mc_dbg_706_ns_state = 2U;   // Running pass
        return;
    }

    // 3) Progress active pass
    if (mc_dbg_706_ns_state == 2U) {
        if ((mc_dbg_80_mv_arm != 1U) || mc_is_killed()) {
            mc_axis_move_abort();
            mc_dbg_706_ns_state  = 4U;
            mc_dbg_708_ns_reason = 6U;   // Aborted mid-motion
            return;
        }

        const MoveState st = mc_axis_move_state();
        if (st == MoveState::Moving) {
            return;
        }

        if (st == MoveState::Done) {
            const uint32_t elapsed_ms = mc_millis() - g_pass_start_ms;
            bool pass_done = false;

            if (g_mode == 1U) {
                if ((g_leg_count >= 2U) && ((g_leg_count % 2U) == 0U) && (elapsed_ms >= MC_NOISE_PASS_MIN_MS)) {
                    pass_done = true;
                }
            } else {
                if ((g_leg_count >= MC_NOISE_ACCEL_LEGS) && ((g_leg_count % 2U) == 0U)) {
                    pass_done = true;
                }
            }

            if (pass_done) {
                if (mc_dbg_703_ns_pass_idx + 1U >= mc_dbg_707_ns_total) {
                    mc_dbg_706_ns_state = 3U;   // Done
                } else {
                    mc_dbg_706_ns_state = 1U;   // Ready for next pass
                }
                return;
            }

            // Start next leg (alternating direction)
            g_forward = !g_forward;
            const uint32_t pass_val   = mc_dbg_704_ns_pass_value;
            const uint32_t cruise_hz  = (g_mode == 1U) ? pass_val : MC_NOISE_ACCEL_CRUISE_HZ;
            const uint32_t start_hz   = (MC_NOISE_START_HZ < cruise_hz) ? MC_NOISE_START_HZ : cruise_hz;
            const uint32_t accel_sps2 = (g_mode == 1U) ? MC_NOISE_FEED_ACCEL_SPS2 : pass_val;

            const StepAxis sa = static_cast<StepAxis>(g_axis_idx);
            if (!mc_axis_move_start_ramp(sa, g_forward, MC_NOISE_LEG_STEPS, start_hz, cruise_hz, accel_sps2)) {
                mc_dbg_706_ns_state  = 4U;
                mc_dbg_708_ns_reason = 5U;   // Start failed
                return;
            }

            g_leg_count = g_leg_count + 1U;
            return;
        }

        // Move failed/aborted
        mc_dbg_706_ns_state  = 4U;
        mc_dbg_708_ns_reason = 6U;
    }
}

}  // namespace mc
