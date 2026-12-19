#pragma once
// Quiet mode service: speed/accel scaling, resonance band avoidance, and motor idle management (steps 16.2, 16.3, 16.4).
// This record belongs to quiet mode settings; M500, M501, M502, and factory reset do not touch it.
// No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Debug variables for Quiet Mode (step 16.2)
extern volatile uint32_t mc_dbg_709_qm_enabled;               // Read-only: 1 = quiet mode enabled
extern volatile uint32_t mc_dbg_710_qm_feed_pct;              // Read-only: feedrate percentage
extern volatile uint32_t mc_dbg_711_qm_acc_pct;               // Read-only: acceleration percentage
extern volatile int32_t  mc_dbg_712_qm_eff_feed_x_x1000;      // Read-only: effective X axis speed (mm/s * 1000)
extern volatile int32_t  mc_dbg_713_qm_eff_acc_print_x1000;   // Read-only: effective print accel (mm/s^2 * 1000)
extern volatile uint32_t mc_dbg_714_qm_store_state;           // Read-only: 0 idle, 1 in progress, 2 done, 3 error
extern volatile uint32_t mc_dbg_715_qm_store_result;          // Read-only: 0 none, 1 success, 2 EEPROM timeout, 3 record invalid, 4 verify failed
extern volatile uint32_t mc_dbg_716_qm_boot_src;              // Read-only: 0 default, 1 from EEPROM, 2 error/default
extern volatile uint32_t mc_dbg_717_qm_clear_force;           // Writable: 1 = invalidate EEPROM record (self-clears)

// Debug variables for Resonance Bands (step 16.3)
extern volatile uint32_t mc_dbg_718_bd_applied_cnt;           // Read-only: count of blocks limited by speed bands
extern volatile uint32_t mc_dbg_719_bd_last_axis;             // Read-only: last axis limited (0=X, 1=Y, 2=Z, 255=none)
extern volatile int32_t  mc_dbg_720_bd_last_from_x1000;      // Read-only: axis speed before limiting (mm/s * 1000)
extern volatile int32_t  mc_dbg_721_bd_last_to_x1000;        // Read-only: axis speed after limiting (mm/s * 1000)
extern volatile uint32_t mc_dbg_722_bd_skipped_cnt;           // Read-only: count of skipped band limits (target below minfeed)

// Debug variables for Stepper Idle (step 16.4)
extern volatile uint32_t mc_dbg_723_id_off_xye_cnt;           // Read-only: auto-off count for XYE drivers
extern volatile uint32_t mc_dbg_724_id_off_z_cnt;             // Read-only: auto-off count for Z driver
extern volatile uint32_t mc_dbg_725_id_xye_s;                 // Read-only: current XYE idle timeout (seconds)
extern volatile uint32_t mc_dbg_726_id_z_s;                   // Read-only: current Z idle timeout (seconds)
extern volatile uint32_t mc_dbg_727_id_elapsed_s;             // Read-only: seconds elapsed since last activity

#ifdef __cplusplus
}

namespace mc {

constexpr uint8_t kQuietBandsPerAxis = 3U;

// Initializes RAM values to macro defaults. Does not touch EEPROM.
void  mc_quiet_init();
// Non-blocking state machine for EEPROM load/save (called from main loop).
void  mc_quiet_poll();

// Quiet mode enable state (RAM only)
bool  mc_quiet_enabled_get();
void  mc_quiet_enabled_set(bool on);

// Scaling percentages (RAM only)
uint8_t mc_quiet_feed_pct_get();
uint8_t mc_quiet_acc_pct_get();
bool  mc_quiet_pct_set(uint8_t feed_pct, uint8_t acc_pct);

// Effective speed and acceleration calculations
float mc_quiet_feed_eff(uint8_t axis);     // axis 0..3 (X, Y, Z, E)
float mc_quiet_acc_eff(uint8_t kind);      // kind 0=print, 1=retract, 2=travel

// Resonance band management (step 16.3)
bool  mc_quiet_band_set(uint8_t axis, uint8_t idx, float lo_mms, float hi_mms); // axis 0..2, idx 0..2; (0,0) clears
bool  mc_quiet_band_get(uint8_t axis, uint8_t idx, float& lo_mms, float& hi_mms);
void  mc_quiet_bands_clear();
float mc_quiet_band_limit(float v_mms, const float axis_mm[3], float len_mm);

// Motor idle timeouts (step 16.4)
bool     mc_quiet_idle_set(uint16_t xye_s, uint16_t z_s);
uint16_t mc_quiet_idle_xye_s_get();
uint16_t mc_quiet_idle_z_s_get();

// Resets RAM values (enable state, percentages, bands, and idle times) to macro defaults
void  mc_quiet_defaults();

// EEPROM storage control
bool  mc_quiet_load_start();
bool  mc_quiet_save_start();
bool  mc_quiet_clear_start();

uint8_t mc_quiet_state();                  // 0 idle, 1 in progress, 2 done, 3 error
uint8_t mc_quiet_result();                 // 0 none, 1 success, 2 EEPROM timeout, 3 record invalid, 4 verify failed

}  // namespace mc
#endif
