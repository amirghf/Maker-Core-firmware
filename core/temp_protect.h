#pragma once
// Watch heating, thermal runaway, and heater failed protections (step 4.7). No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// Temperatures are x10 and times are in seconds (from config/mc_config.h).
constexpr uint32_t kExWatchPeriodS     = MC_HOTEND_WATCH_PERIOD_S;    // Extruder: watch heating period
constexpr int32_t  kExWatchRiseX10     = MC_HOTEND_WATCH_RISE_C * 10;  // Extruder: required rise per window
constexpr int32_t  kExRunawayHystX10   = MC_HOTEND_RUNAWAY_HYST_C * 10; // Extruder: runaway hysteresis
constexpr uint32_t kExRunawayPeriodS   = MC_HOTEND_RUNAWAY_PERIOD_S;  // Extruder: thermal runaway period
constexpr uint32_t kExFailedPeriodS    = MC_HOTEND_FAILED_PERIOD_S;   // Extruder: max time to reach target

constexpr uint32_t kBedWatchPeriodS    = MC_BED_WATCH_PERIOD_S;   // Bed: watch heating period
constexpr int32_t  kBedWatchRiseX10    = MC_BED_WATCH_RISE_C * 10; // Bed: required rise per window
constexpr int32_t  kBedRunawayHystX10  = MC_BED_RUNAWAY_HYST_C * 10; // Bed: runaway hysteresis
constexpr uint32_t kBedRunawayPeriodS  = MC_BED_RUNAWAY_PERIOD_S; // Bed: thermal runaway period
constexpr uint32_t kBedFailedPeriodS   = MC_BED_FAILED_PERIOD_S;  // Bed: max time to reach target

// Scheduler task (every 100 ms). Calls mc_kill if condition fails.
void mc_temp_protect_poll();

}  // namespace mc
