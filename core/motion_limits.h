#pragma once
// Motion speed and acceleration limits (step 5.11): M203, M204, and M205.
// Maintains state only, no hardware access.
// No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// Default values (temporary until EEPROM storage in step 7)
constexpr float kMlimDefaultFeedXMmS = MC_MAX_FEED_X_MM_S;
constexpr float kMlimDefaultFeedYMmS = MC_MAX_FEED_Y_MM_S;
constexpr float kMlimDefaultFeedZMmS = MC_MAX_FEED_Z_MM_S;
constexpr float kMlimDefaultFeedEMmS = MC_MAX_FEED_E_MM_S;

constexpr float kMlimMinFeedMmS = 0.1f;
constexpr float kMlimMaxFeedMmS = 1000.0f;

constexpr float kMlimDefaultAccPrint   = MC_ACCEL_PRINT_MM_S2;
constexpr float kMlimDefaultAccRetract = MC_ACCEL_RETRACT_MM_S2;
constexpr float kMlimDefaultAccTravel  = MC_ACCEL_TRAVEL_MM_S2;

constexpr float kMlimMinAccMmS2 = 1.0f;
constexpr float kMlimMaxAccMmS2 = 10000.0f;

constexpr float kMlimDefaultMinFeedMmS = MC_MIN_FEED_MM_S;
constexpr float kMlimMinMinFeedMmS     = 0.1f;
constexpr float kMlimMaxMinFeedMmS     = 100.0f;

// Call once at startup.
void mc_mlim_init();
// Scheduler task (every 100 ms): updates debug variables.
void mc_mlim_poll();

// Max feedrate per axis (mm/s): axis: 0=X, 1=Y, 2=Z, 3=E. Bad axis -> 1.0f
float mc_mlim_feed_get(uint8_t axis);
// false if bad axis or value outside [0.1, 1000] or NaN; in that case nothing changes.
bool mc_mlim_feed_set(uint8_t axis, float mm_s);

// Acceleration per type (mm/s²): kind: 0=print, 1=retract, 2=travel. Bad kind -> 100.0f
float mc_mlim_acc_get(uint8_t kind);
// false if bad kind or value outside [1, 10000] or NaN; in that case nothing changes.
bool mc_mlim_acc_set(uint8_t kind, float mm_s2);

// Minimum start and end feedrate (mm/s)
float mc_mlim_minfeed_get();
// false if value outside [0.1, 100] or NaN; in that case nothing changes.
bool mc_mlim_minfeed_set(float mm_s);

// Debug counter: refused commands
void mc_mlim_note_refused();

}  // namespace mc
