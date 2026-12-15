// Core stepper outputs (step 5.1). No ST headers included here.
#include "stepper_out.h"
#include "../config/mc_config.h"
#include "step_gen.h"
#include "hal_time.h"
#include "error.h"
#include "homing.h"
#include "kinematics.h"   // Step 15.2

// Debug variables; viewed with Live Expressions in CubeIDE.
extern "C" {
volatile uint32_t mc_dbg_56_st_arm        = 0;  // For testing: Write-only. 1 = stepper test enabled. 0 = all disabled.
volatile uint32_t mc_dbg_57_st_axis       = 0;  // For testing: Write-only. Test axis: 0 = X, 1 = Y, 2 = Z, 3 = E.
volatile uint32_t mc_dbg_58_st_enable     = 0;  // For testing: Write-only. 1 = enable selected axis driver, 0 = disable.
volatile uint32_t mc_dbg_59_st_dir        = 0;  // For testing: Write-only. Logical direction: 0 = negative, 1 = positive.
volatile uint32_t mc_dbg_60_st_pulses     = 0;  // For testing: Write-only. Number of pulses to send; decrements with each pulse to zero.
volatile uint32_t mc_dbg_61_st_per_poll   = 4;  // For testing: Write-only. Pulses per 10 ms task. Initial value 4. Allowed range 1 to 20.
volatile uint32_t mc_dbg_62_st_en_pins    = 0;  // For testing: Read-only. Bitmask of active drivers from actual EN pin levels: bit0 X, bit1 Y, bit2 Z, bit3 E.
volatile uint32_t mc_dbg_63_st_dir_pins   = 0;  // For testing: Read-only. Bitmask of logical directions for four axes.
volatile uint32_t mc_dbg_64_st_emitted    = 0;  // For testing: Read-only. Total pulses emitted since power-on.
volatile uint32_t mc_dbg_65_st_step_high  = 0;  // For testing: Read-only. Bitmask of STEP pins currently HIGH (should always be 0).
volatile uint32_t mc_dbg_66_st_refused    = 0;  // For testing: Read-only. Number of rejected requests.
volatile uint32_t mc_dbg_67_st_idle_off   = 0;  // For testing: Read-only. Number of automatic idle driver disables.
}

namespace mc {
namespace {

constexpr uint32_t kPollMs       = 10U;
constexpr uint32_t kPerPollMin   = 1U;
constexpr uint32_t kPerPollMax   = 20U;
constexpr uint32_t kTestIdleMs   = MC_STEPPER_IDLE_DISABLE_MS;   // Automatic driver disable timeout (from config/mc_config.h)

uint32_t g_last_activity_ms = 0U;
bool     g_prev_arm_was_one = false;

}  // namespace

void mc_stepper_out_init() {
    mc_motor_disable_all();
    mc_dbg_56_st_arm        = 0U;
    mc_dbg_57_st_axis       = 0U;
    mc_dbg_58_st_enable     = 0U;
    mc_dbg_59_st_dir        = 0U;
    mc_dbg_60_st_pulses     = 0U;
    mc_dbg_61_st_per_poll   = 4U;
    mc_dbg_62_st_en_pins    = 0U;
    mc_dbg_63_st_dir_pins   = 0U;
    mc_dbg_64_st_emitted    = 0U;
    mc_dbg_65_st_step_high  = 0U;
    mc_dbg_66_st_refused    = 0U;
    mc_dbg_67_st_idle_off   = 0U;
    g_last_activity_ms      = mc_millis();
    g_prev_arm_was_one      = false;
}

bool mc_motor_enable(StepAxis axis, bool on) {
    if (mc_is_killed()) { return false; }
    if (on && mc_kin_virtual_get()) { return false; }   // Step 15.2: drivers cannot be enabled in virtual mode
    const uint8_t idx = static_cast<uint8_t>(axis);
    if (idx >= static_cast<uint8_t>(StepAxis::Count)) { return false; }
    mc_stepper_enable(axis, on);
    if (on) {
        g_last_activity_ms = mc_millis();
    } else if (axis == StepAxis::Z) {
        mc_homing_note_z_driver_off();
    }
    return true;
}

void mc_motor_disable_all() {
    for (uint8_t i = 0U; i < static_cast<uint8_t>(StepAxis::Count); ++i) {
        mc_stepper_enable(static_cast<StepAxis>(i), false);
    }
    mc_homing_note_z_driver_off();
}

void mc_stepper_out_poll() {
    // 1) Return immediately if board is killed
    if (mc_is_killed()) { return; }

    // 3) Clamp mc_dbg_61_st_per_poll between 1 and 20
    if (mc_dbg_61_st_per_poll < kPerPollMin) {
        mc_dbg_61_st_per_poll = kPerPollMin;
    } else if (mc_dbg_61_st_per_poll > kPerPollMax) {
        mc_dbg_61_st_per_poll = kPerPollMax;
    }

    // 4) If arm is 0
    if (mc_dbg_56_st_arm == 0U) {
        if (g_prev_arm_was_one) {
            mc_motor_disable_all();
            mc_dbg_58_st_enable = 0U;
            mc_dbg_60_st_pulses = 0U;
        }
        if (mc_dbg_60_st_pulses > 0U) {
            mc_dbg_60_st_pulses = 0U;
            mc_dbg_66_st_refused = mc_dbg_66_st_refused + 1U;
        }
        g_prev_arm_was_one = false;
        goto update_debug;
    }

    // 5) If axis index is invalid (> 3)
    if (mc_dbg_57_st_axis > 3U) {
        mc_dbg_57_st_axis = 0U;
        mc_dbg_66_st_refused = mc_dbg_66_st_refused + 1U;
        mc_dbg_58_st_enable = 0U;
        mc_dbg_60_st_pulses = 0U;
        g_prev_arm_was_one = true;
        goto update_debug;
    }

    {
        const StepAxis axis = static_cast<StepAxis>(mc_dbg_57_st_axis);

        // 6) Apply mc_dbg_58_st_enable to selected axis
        if ((mc_dbg_58_st_enable == 1U) && !mc_kin_virtual_get()) {
            if (!mc_stepper_is_enabled(axis)) {
                mc_stepper_enable(axis, true);
                g_last_activity_ms = mc_millis();
            }
        } else {
            mc_stepper_enable(axis, false);
        }

        // 7) If pulses requested
        if (mc_dbg_60_st_pulses > 0U) {
            if (mc_stepgen_busy()) {
                mc_dbg_60_st_pulses = 0U;
                mc_dbg_66_st_refused = mc_dbg_66_st_refused + 1U;
            } else if (!mc_stepper_is_enabled(axis)) {
                mc_dbg_60_st_pulses = 0U;
                mc_dbg_66_st_refused = mc_dbg_66_st_refused + 1U;
            } else {
                mc_stepper_set_dir(axis, mc_dbg_59_st_dir != 0U);
                const uint32_t n = (mc_dbg_61_st_per_poll < mc_dbg_60_st_pulses)
                                   ? mc_dbg_61_st_per_poll
                                   : mc_dbg_60_st_pulses;
                for (uint32_t i = 0U; i < n; ++i) {
                    mc_stepper_pulse(axis);
                }
                mc_dbg_60_st_pulses -= n;
                mc_dbg_64_st_emitted += n;
                g_last_activity_ms = mc_millis();
            }
        }

        // 8) Automatic idle
        if ((mc_dbg_56_st_arm == 1U) && mc_stepper_is_enabled(axis) &&
            (mc_dbg_60_st_pulses == 0U) && !mc_stepgen_busy() &&
            mc_time_elapsed_ms(g_last_activity_ms, kTestIdleMs)) {
            mc_motor_disable_all();
            mc_dbg_58_st_enable = 0U;
            mc_dbg_67_st_idle_off = mc_dbg_67_st_idle_off + 1U;
        }
    }

    g_prev_arm_was_one = true;

update_debug:
    // 9) Update read-only debug variables from actual pin levels
    {
        uint32_t en_pins   = 0U;
        uint32_t dir_pins  = 0U;
        uint32_t step_high = 0U;
        for (uint8_t i = 0U; i < static_cast<uint8_t>(StepAxis::Count); ++i) {
            const StepAxis a = static_cast<StepAxis>(i);
            if (mc_stepper_is_enabled(a))  { en_pins   |= (1U << i); }
            if (mc_stepper_get_dir(a))      { dir_pins  |= (1U << i); }
            if (mc_stepper_step_level(a))   { step_high |= (1U << i); }
        }
        mc_dbg_62_st_en_pins   = en_pins;
        mc_dbg_63_st_dir_pins  = dir_pins;
        mc_dbg_65_st_step_high = step_high;
    }
}

}  // namespace mc
