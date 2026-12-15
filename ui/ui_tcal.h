#pragma once
// Touch calibration screen (TOUCH CAL - screen 9) (step 8.15).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Touch calibration screen debug variables (step 8.15)
extern volatile uint32_t mc_dbg_362_touch_cal_force;   // Write-only: 0 no effect, 1 and, 2 and, 3 ‌
extern volatile uint32_t mc_dbg_363_touch_state;       // Read-only: 0 idle, 1 to 3 wait point, 4 calculate, 5 test, 6 save, 7 done
extern volatile int      mc_dbg_369_touch_cal_ok;      // Read-only: 1- pending, 1 success, 0 failed
extern volatile uint32_t mc_dbg_370_touch_cal_src;     // Read-only: 0 not calibrated, 1 from EEPROM, 2 just calibrated
extern volatile uint32_t mc_dbg_371_touch_save_result; // Read-only: 0 pending, 1 success, 2 failed

#ifdef __cplusplus
}

namespace mc {

enum class TcalResult : uint8_t {
    Stay      = 0,
    Done      = 1,
    Cancelled = 2
};

// Start and initialize calibration screen
void mc_ui_tcal_open();

// Calibration screen scheduler task (non-blocking)
TcalResult mc_ui_tcal_poll();

}  // namespace mc
#endif
