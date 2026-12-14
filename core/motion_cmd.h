#pragma once
// Execution of G0 and G1 motion commands (step 5.11).
// No ST header is included here.
#include <stdint.h>
#include "gcode_handlers.h"

namespace mc {

// Call once at startup.
void mc_gmove_init();
// Scheduler task (every 100 ms): updates debug variables.
void mc_gmove_poll();

// Execute a G0 or G1 move.
GcodeStatus mc_gmove_run(const GcodeCommand& cmd, bool first_call);

// Debug counter: refused M17/M18/M84 command
void mc_gmove_note_mt_refused();

// M220 speed factor (percent, 10 to 500) (step 11.3)
uint32_t mc_motion_speed_factor_get();
bool mc_motion_speed_factor_set(uint32_t pct);

// M221 flow factor (percent, 10 to 200) (step 11.3)
uint32_t mc_motion_flow_factor_get();
bool mc_motion_flow_factor_set(uint32_t pct);

}  // namespace mc
