#pragma once
// Quiet mode settings, EEPROM persistence, resonance speed limit bands, and idle times (steps 16.2, 16.3, 16.4).
// This record belongs to user quiet mode settings; M500, M501, M502, and factory reset do NOT touch it.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint8_t kQuietBandsPerAxis = 3U;

void     mc_quiet_init();                      // Sets defaults from macros. Does not touch EEPROM.
void     mc_quiet_poll();                      // Non-blocking EEPROM state machine (one step per call).
bool     mc_quiet_enabled_get();
void     mc_quiet_enabled_set(bool on);        // RAM only
uint8_t  mc_quiet_feed_pct_get();
uint8_t  mc_quiet_acc_pct_get();
bool     mc_quiet_pct_set(uint8_t feed_pct, uint8_t acc_pct);  // false if outside [MC_QUIET_PCT_MIN, MC_QUIET_PCT_MAX]
float    mc_quiet_feed_eff(uint8_t axis);      // axis 0..3 (X,Y,Z,E)
float    mc_quiet_acc_eff(uint8_t kind);       // kind 0=print, 1=retract, 2=travel
void     mc_quiet_defaults();                  // Resets RAM values (including bands and idle times) to macro defaults
bool     mc_quiet_load_start();
bool     mc_quiet_save_start();
bool     mc_quiet_clear_start();               // Invalidates the record
uint8_t  mc_quiet_state();                   // 0 idle, 1 in progress, 2 done, 3 error
uint8_t  mc_quiet_result();                  // 0 none, 1 success, 2 EEPROM timeout, 3 record invalid, 4 verify failed

// Section 16.3 resonance bands
bool     mc_quiet_band_set(uint8_t axis, uint8_t idx, float lo_mms, float hi_mms); // axis 0..2, idx 0..2; (0,0) clears
bool     mc_quiet_band_get(uint8_t axis, uint8_t idx, float& lo_mms, float& hi_mms);
void     mc_quiet_bands_clear();
float    mc_quiet_band_limit(float v_mms, const float axis_mm[3], float len_mm);

// Section 16.4 idle times
bool     mc_quiet_idle_set(uint16_t xye_s, uint16_t z_s);   // 0 = never, otherwise MC_IDLE_MIN_S..MC_IDLE_MAX_S; false and no change otherwise
uint16_t mc_quiet_idle_xye_s_get();
uint16_t mc_quiet_idle_z_s_get();

}  // namespace mc
