#pragma once
// Motion modes and units (step 5.8): absolute/relative mode, E mode, steps per mm (M92) and feedrate.
// No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr float kModeDefaultStepsPerMm[4] = { MC_STEPS_PER_MM_X, MC_STEPS_PER_MM_Y, MC_STEPS_PER_MM_Z, MC_STEPS_PER_MM_E }; // Default steps per mm for each axis (step 6.7, temporary until step 7)
constexpr float kModeMinStepsPerMm     = 1.0f;      // Minimum allowed value for M92
constexpr float kModeMaxStepsPerMm     = 10000.0f;  // Maximum allowed value for M92
constexpr float kModeDefaultFeedMmMin  = MC_DEFAULT_FEED_MM_MIN; // Default feedrate (mm/min)
constexpr float kModeMinFeedMmMin      = 1.0f;      // Minimum allowed feedrate
constexpr float kModeMaxFeedMmMin      = 60000.0f;  // Maximum allowed feedrate
constexpr float kModeMaxPositionMm     = 99999.0f;  // Maximum position magnitude allowed in G92

// Call once at startup.
void mc_mode_init();
// Scheduler task (every 100 ms): updates debug variables and runs feedrate test path.
void mc_mode_poll();

// G90 -> false, G91 -> true
bool mc_mode_relative_get();
void mc_mode_relative_set(bool relative);
// M82 -> false, M83 -> true. Effective E is relative if G91 or M83 is active.
bool mc_mode_e_relative_get();
void mc_mode_e_relative_set(bool relative);

// Steps per mm for each axis (0 = X, 1 = Y, 2 = Z, 3 = E). Bad axis -> default value.
float mc_mode_spmm_get(uint8_t axis);
// false if bad axis or value out of range (or NaN); in that case nothing changes.
bool mc_mode_spmm_set(uint8_t axis, float value);

// Current feedrate. mc_mode_feed_get_mms is feedrate in mm/s (feedrate / 60).
float mc_mode_feed_get_mmin();
float mc_mode_feed_get_mms();
// false if value out of range (or NaN); in that case nothing changes.
bool mc_mode_feed_set(float mm_per_min);

// Debug counters: accepted / refused command
void mc_mode_note_applied();
void mc_mode_note_refused();

}  // namespace mc
