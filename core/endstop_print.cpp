// Endstop check during print (step 10.8).
#include "endstop_print.h"
#include "endstop.h"
#include "print_state.h"
#include "homing.h"
#include "probe.h"
#include "quick_stop.h"
#include "error.h"
#include "alert.h"

extern "C" {
volatile uint32_t mc_dbg_475_esp_enable    = MC_ENDSTOP_PRINT_CHECK_DEFAULT;
volatile uint32_t mc_dbg_476_esp_trip_cnt  = 0U;
volatile uint32_t mc_dbg_477_esp_last_mask = 0U;
volatile uint32_t mc_dbg_488_esp_latched   = 0U;
}

namespace mc {
namespace {

bool g_latched = false; // One-time latch to prevent repeated stops and alerts until endstop is released (step 10.8)

}  // namespace

void mc_endstop_print_init() {
    g_latched = false;
    mc_dbg_475_esp_enable    = MC_ENDSTOP_PRINT_CHECK_DEFAULT;
    mc_dbg_476_esp_trip_cnt  = 0U;
    mc_dbg_477_esp_last_mask = 0U;
    mc_dbg_488_esp_latched   = 0U;
}

void mc_endstop_print_poll() {
    if ((mc_dbg_475_esp_enable == 0U) || !mc_print_active()) {
        g_latched = false;
        mc_dbg_488_esp_latched = 0U;
        return;
    }

    if (mc_homing_busy() || mc_probe_busy()) {
        mc_dbg_488_esp_latched = g_latched ? 1U : 0U;
        return;
    }

    uint32_t mask = 0U;
    for (uint8_t i = 0U; i < 3U; ++i) {
        if (mc_endstop_triggered(i)) {
            mask |= (1U << i);
        }
    }

    if (mask == 0U) {
        g_latched = false;
        mc_dbg_488_esp_latched = 0U;
        return;
    }

    if (g_latched) {
        mc_dbg_488_esp_latched = 1U;
        return;
    }

    // Only on first transition from inactive to active: one-time stop and latch
    g_latched = true;
    mc_dbg_488_esp_latched = 1U;

    mc_quick_stop();
    mc_dbg_476_esp_trip_cnt  = mc_dbg_476_esp_trip_cnt + 1U;
    mc_dbg_477_esp_last_mask = mask;
    // Step 10.13: Use mc_alert_raise to report error
    mc_alert_raise(AlertLevel::Error, "ENDSTOP TRIGGERED DURING PRINT", "CODE 14 - ENDSTOP DURING PRINT");
}

}  // namespace mc
