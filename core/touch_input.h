#pragma once
// MakerCore touch input service (step 8.15).
// Uses only hal_touch.h, touch.h, and hal_time.h. No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Touch service debug variables (step 8.15)
extern volatile uint32_t mc_dbg_364_touch_pressed;     // Read-only: 1 = screen pressed after debounce
extern volatile uint32_t mc_dbg_365_touch_raw_x;       // Read-only: last raw X coordinate
extern volatile uint32_t mc_dbg_366_touch_raw_y;       // Read-only: last raw Y coordinate
extern volatile uint32_t mc_dbg_367_touch_x;           // Read-only: last pixel X coordinate
extern volatile uint32_t mc_dbg_368_touch_y;           // Read-only: last pixel Y coordinate
extern volatile uint32_t mc_dbg_372_touch_down_cnt;    // Read-only: total press events count
extern volatile uint32_t mc_dbg_373_touch_up_cnt;      // Read-only: total release events count
extern volatile uint32_t mc_dbg_376_touch_enable;      // Write-only: 0 = touch service disabled (default 1)

#ifdef __cplusplus
}

namespace mc {

// Initialize touch input service (and calls mc_touch_init)
void mc_touchin_init();

// Touch scheduler task (runs every MC_TOUCH_POLL_MS milliseconds)
void mc_touchin_poll();

// Is finger currently pressed on screen (after debounce)?
bool mc_touchin_is_down();

// Total touch press events count since boot (step 8.19)
uint32_t mc_touchin_down_count();

// Last valid raw coordinates while finger is down
bool mc_touchin_raw(uint16_t* rx, uint16_t* ry);

// Pixel coordinates (after mc_touch_apply); false if not pressed or not calibrated
bool mc_touchin_pos(uint16_t* x, uint16_t* y);

// Press event (one-shot, clears pending state)
bool mc_touchin_take_down();

// Release event (one-shot, clears pending state)
bool mc_touchin_take_up();

// Pixel coordinates at press instant (first valid point after press confirmation). false if not available.
bool mc_touchin_press_pos(uint16_t* x, uint16_t* y);

// Last valid pixel coordinates (persists after release). false if never valid.
bool mc_touchin_last_pos(uint16_t* x, uint16_t* y);

}  // namespace mc
#endif
