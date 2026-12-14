#pragma once
// Saving and loading display settings (screen sleep time and auto menu exit time) on EEPROM (step 8.21).
// This record belongs to the UI, not print settings;
// therefore M500, M502, and factory reset do not read, write, or erase it.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint16_t kDispSetAddr = MC_DISPSET_ADDR;   // Record address in EEPROM

// Sets default values from macros. Does not touch EEPROM.
void mc_dispset_init();
// Non-blocking state machine; only one step per cycle (called from scheduler).
void mc_dispset_poll();

// Current values in RAM (seconds). 0 = never.
uint32_t mc_dispset_screen_off_s();
uint32_t mc_dispset_menu_exit_s();

// Changes values in RAM only. Returns false and changes nothing if either value exceeds MC_UI_DISP_MAX_S.
bool mc_dispset_set_values(uint32_t screen_off_s, uint32_t menu_exit_s);

// Reads record from EEPROM and applies it (if record is valid).
bool mc_dispset_load_start();
// Saves current values to EEPROM (with verification).
bool mc_dispset_save_start();
// Invalidates record (writing zero); RAM values remain unchanged.
bool mc_dispset_clear_start();

// State: 0 idle, 1 in progress, 2 completed successfully, 3 error
uint8_t mc_dispset_state();
// Result code: 0 no operation done yet, 1 success, 2 EEPROM timeout/unresponsive, 3 record invalid (or not saved yet), 4 verify failed
uint8_t mc_dispset_result();

}  // namespace mc
