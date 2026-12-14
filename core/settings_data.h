#pragma once
// Firmware settings collect, check, and apply (step 7.3).
// No ST headers included here.
#include <stdint.h>
#include "settings_store.h"

namespace mc {

// Writes current settings into out and returns length (0 means failure)
uint16_t mc_cfg_collect(uint8_t* out, uint16_t max_len);

// 0 means valid; 4 wrong size or version; 5 invalid value
uint8_t mc_cfg_check(const uint8_t* in, uint16_t len);

// Should only be called after successful check. Applies settings in RAM.
bool mc_cfg_apply(const uint8_t* in, uint16_t len);

// Resets all settings to default values.
void mc_cfg_apply_defaults();

// Log debug state of commands M500 through M503
void mc_cfg_note(uint32_t cmd, uint8_t result, uint16_t len, uint8_t store_res);

}  // namespace mc
