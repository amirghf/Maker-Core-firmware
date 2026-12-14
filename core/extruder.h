#pragma once
// Extruder (step 5.9): cold extrusion prevention and M302 command.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr int32_t kExDefaultMinTempX10 = MC_EXTRUDE_MIN_TEMP_C * 10;   // Default minimum extrusion temperature x10 (from config/mc_config.h)
constexpr int32_t kExMaxMinTempDeg     = 275;    // Maximum allowed S value in M302 (degrees)

// Called once at initialization.
void mc_extruder_init();
// Scheduler task (every 100 ms): updates debug variables.
void mc_extruder_poll();

// Is extrusion (E motion) currently allowed? (Rules in step description above)
bool mc_extruder_allowed();

// Minimum extrusion temperature x10. Returns false if outside 0 to 275 deg C (0 to 2750 x10); changes nothing in that case.
int32_t mc_extruder_min_temp_x10_get();
bool mc_extruder_min_temp_x10_set(int32_t t_x10);

// Cold extrusion: true = allowed (prevention off). M302 P1 -> true, M302 P0 -> false
bool mc_extruder_cold_ok_get();
void mc_extruder_cold_ok_set(bool on);

// Debug counter: count of blocks refused due to cold extrusion
void mc_extruder_note_refused();

}  // namespace mc
