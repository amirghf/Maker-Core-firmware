// Stepper idle automatic driver cutoff for quiet operation (step 16.4).
// WARNING: Disabling Z driver may cause bed drop on unpowered Z lead screws.
// No ST headers included here.
#include "stepper_idle.h"
#include "quiet_mode.h"
#include "motion_queue.h"
#include "step_gen.h"
#include "axis_move.h"
#include "homing.h"
#include "probe.h"
#include "print_state.h"
#include "filament_change.h"
#include "temp_wait.h"
#include "stepper_out.h"
#include "hal_stepper.h"
#include "hal_time.h"
#include "../config/mc_config.h"

extern "C" {
extern volatile uint32_t mc_dbg_723_id_off_xye_cnt;
extern volatile uint32_t mc_dbg_724_id_off_z_cnt;
extern volatile uint32_t mc_dbg_727_id_elapsed_s;
}

namespace mc {
namespace {

uint32_t g_last_activity_ms = 0U;
bool     g_prev_en[4]       = {false, false, false, false};

}  // namespace

void mc_idle_init() {
    g_last_activity_ms      = mc_millis();
    mc_dbg_723_id_off_xye_cnt = 0U;
    mc_dbg_724_id_off_z_cnt   = 0U;
    mc_dbg_727_id_elapsed_s   = 0U;

    for (uint8_t i = 0U; i < 4U; ++i) {
        g_prev_en[i] = mc_stepper_is_enabled(static_cast<StepAxis>(i));
    }
}

void mc_idle_poll() {
    const uint32_t now_ms = mc_millis();

    // Check driver enable states for rising edge (motor powered on)
    bool driver_rising = false;
    for (uint8_t i = 0U; i < 4U; ++i) {
        const bool cur_en = mc_stepper_is_enabled(static_cast<StepAxis>(i));
        if (cur_en && !g_prev_en[i]) {
            driver_rising = true;
        }
        g_prev_en[i] = cur_en;
    }

    // Check system activity
    const bool active = driver_rising || mc_mq_busy() || mc_stepgen_busy() ||
                       mc_axis_move_busy() || mc_homing_busy() || mc_probe_busy() ||
                       mc_print_active() || mc_filchg_active() || mc_temp_wait_active();

    if (active || !mc_quiet_enabled_get()) {
        g_last_activity_ms     = now_ms;
        mc_dbg_727_id_elapsed_s = 0U;
        return;
    }

    const uint32_t elapsed_ms = now_ms - g_last_activity_ms;
    const uint32_t elapsed_s  = elapsed_ms / 1000U;
    mc_dbg_727_id_elapsed_s   = elapsed_s;

    // Check XYE idle cutoff timeout
    const uint16_t idle_xye_s = mc_quiet_idle_xye_s_get();
    if ((idle_xye_s > 0U) && (elapsed_s >= idle_xye_s)) {
        const bool x_on = mc_stepper_is_enabled(StepAxis::X);
        const bool y_on = mc_stepper_is_enabled(StepAxis::Y);
        const bool e_on = mc_stepper_is_enabled(StepAxis::E);
        if (x_on || y_on || e_on) {
            (void)mc_motor_enable(StepAxis::X, false);
            (void)mc_motor_enable(StepAxis::Y, false);
            (void)mc_motor_enable(StepAxis::E, false);
            mc_dbg_723_id_off_xye_cnt = mc_dbg_723_id_off_xye_cnt + 1U;
        }
    }

    // Check Z idle cutoff timeout (WARNING: Z bed may drop if unpowered)
    const uint16_t idle_z_s = mc_quiet_idle_z_s_get();
    if ((idle_z_s > 0U) && (elapsed_s >= idle_z_s)) {
        const bool z_on = mc_stepper_is_enabled(StepAxis::Z);
        if (z_on) {
            (void)mc_motor_enable(StepAxis::Z, false);
            mc_dbg_724_id_off_z_cnt = mc_dbg_724_id_off_z_cnt + 1U;
        }
    }
}

}  // namespace mc
