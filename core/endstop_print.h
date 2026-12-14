#pragma once
// Endstop check during print (step 10.8): If machine is printing and an endstop is triggered, print stops.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Debug variables (step 10.8)
extern volatile uint32_t mc_dbg_475_esp_enable;    // Writable: 1 = enabled, 0 = disabled (default from MC_ENDSTOP_PRINT_CHECK_DEFAULT)
extern volatile uint32_t mc_dbg_476_esp_trip_cnt;  // Read-only: Count of stops caused by endstop during print
extern volatile uint32_t mc_dbg_477_esp_last_mask; // Read-only: Endstop mask of last stop (bit 0=X, 1=Y, 2=Z)
extern volatile uint32_t mc_dbg_488_esp_latched;   // Read-only: 1 = stop triggered and won't re-trigger until endstop is released or print mode ends (step 10.8)

#ifdef __cplusplus
}

namespace mc {

constexpr uint32_t kEndstopPrintPollMs = 10U; // Scheduler poll period (milliseconds)

// Called once at initialization.
void mc_endstop_print_init();

// Scheduler task (every 10 ms): polls endstops during print.
void mc_endstop_print_poll();

}  // namespace mc
#endif
