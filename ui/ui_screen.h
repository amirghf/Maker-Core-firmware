#pragma once
// Automatic screen sleep and wake on idle (step 8.19) and auto menu exit (step 8.20).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t mc_dbg_417_scr_sleep_en;     // Write-only: 0 = never turn off screen (default 1)
extern volatile uint32_t mc_dbg_418_scr_state;        // Read-only: 0 = screen on, 1 = screen off (backlight off)
extern volatile uint32_t mc_dbg_419_scr_idle_ms;      // Read-only: Idle duration since last encoder rotation/press or touch (ms)
extern volatile uint32_t mc_dbg_420_scr_timeout_s;    // Write-only: Idle timeout to screen off in seconds (for testing). 0 = DISPLAY setting (default 60s)
extern volatile uint32_t mc_dbg_421_scr_sleep_cnt;    // Read-only: Count of times screen turned off
extern volatile uint32_t mc_dbg_422_scr_wake_cnt;     // Read-only: Count of times screen turned on
extern volatile uint32_t mc_dbg_423_scr_wake_src;     // Read-only: Last wake source (0 = no input / sleep cleared, 1 = encoder, 2 = touch)

extern volatile uint32_t mc_dbg_428_scr_menu_tmo_s;   // Write-only: Idle timeout to auto menu exit in seconds (for testing). 0 = DISPLAY setting (default 30s)
extern volatile uint32_t mc_dbg_429_scr_exit_cnt;     // Read-only: Count of times that UI and from and or subscreen to HOME screen return

#ifdef __cplusplus
}

namespace mc {

// Initial values of variables and counters (called at end of mc_ui_init).
void mc_ui_screen_init();

// Called once per mc_ui_poll cycle (before processing screens).
// can_sleep = true allows screen off (home screen & normal operation only).
// can_exit = true marks subscreens that auto-return to home after idle.
// Returns true when UI should return to home screen immediately (step 8.20).
bool mc_ui_screen_poll(bool can_sleep, bool can_exit);

// Is display currently off?
bool mc_ui_screen_is_asleep();

// Explicitly turn on display (step 9.1)
void mc_ui_screen_wake();

}  // namespace mc
#endif
