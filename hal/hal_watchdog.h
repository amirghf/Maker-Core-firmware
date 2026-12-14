#pragma once
// Board-independent Watchdog interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Enables Watchdog with timeout duration (milliseconds, between 100 and 8000).
// Once enabled, cannot be disabled. Also records previous reset reason here.
void mc_watchdog_start(uint32_t timeout_ms);
// Refreshes Watchdog counter. Does nothing if Watchdog is not enabled.
void mc_watchdog_feed();
// Is Watchdog active?
bool mc_watchdog_active();
// Was last board reset caused by Watchdog? (Valid after mc_watchdog_start)
bool mc_watchdog_was_reset();

}  // namespace mc

extern "C" {
#endif

// Bridge for C code (main.c)
void mc_watchdog_start_c(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif
