#pragma once
// Homing (step 6.3 and 6.7): Two-stage G28 command for X and Y, and Z safe homing with BLTouch and safe point (100, 60).
// Homing direction for all axes is negative; after homing X and Y positions are zero and Z equals negative probe Z offset.
// No ST header is included here.
#include <stdint.h>
#include "gcode_handlers.h"

namespace mc {

// Call once at startup.
void mc_homing_init();
// Scheduler task (every 100 ms): updates debug variables.
void mc_homing_poll();
// Homed axes mask (bit 0 = X, 1 = Y, 2 = Z)
uint8_t mc_homing_homed_mask();
// Is homing currently running?
bool mc_homing_busy();
// Execute G28. Returns Busy until finished and does not block.
GcodeStatus mc_homing_run(const GcodeCommand& cmd, bool first_call);
// Notification of Z driver disable (step 6.3 and 6.7)
void mc_homing_note_z_driver_off();

}  // namespace mc
