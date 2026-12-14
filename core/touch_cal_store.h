#pragma once
// Save and load touch calibration coefficients to EEPROM (step 8.15).
// Touch calibration is specific to board hardware and display, not print settings;
// therefore M500, M502, and factory reset do not read, write, or erase this record.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint16_t kTouchCalAddr = MC_TOUCH_CAL_ADDR; // Address 512

void mc_tcal_store_init();
void mc_tcal_store_poll();   // Non-blocking state machine; one step per tick

// Request read and apply coefficients (via mc_touch_set_coef if CRC, magic, and version are valid)
bool mc_tcal_store_load_start();

// Save current coefficients (mc_touch_get_coef)
bool mc_tcal_store_save_start();

// Invalidate record (writes zero magic)
bool mc_tcal_store_clear_start();

// Module storage state: 0 idle, 1 in progress, 2 success finished, 3 error
uint8_t mc_tcal_store_state();

// Result code: 0 pending, 1 success, 2 EEPROM error/no response, 3 record invalid, 4 verify failed, 5 request invalid
uint8_t mc_tcal_store_result();

}  // namespace mc
