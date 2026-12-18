#pragma once
// Arc moves G2 (clockwise) and G3 (counter-clockwise) in XY plane (step 15.7-ص-5).
// Generates linear segments passed to mc_gmove_run.
// No ST headers included here.
#include <stdint.h>
#include "gcode_handlers.h"
#include "gcode_parser.h"
#include "../config/mc_config.h"

namespace mc {

// Resets/aborts active arc move. Call on boot and quick_stop.
void mc_arc_abort();

// Common handler for G2 and G3. is_cw = true for G2 (clockwise), false for G3 (counter-clockwise).
GcodeStatus mc_arc_run(const GcodeCommand& cmd, bool first_call, bool is_cw);

}  // namespace mc
