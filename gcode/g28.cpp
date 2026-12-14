// G28: Two-stage homing for X and Y, and safe Z homing with BLTouch (step 6.3 & 6.7).
// G28 without parameters = X, Y, and Z. G28 X Y = specified axes only.
// Main logic is in core/homing.cpp.
#include "gcode_handlers.h"
#include "homing.h"

namespace mc {

GcodeStatus mc_gcode_g28(const GcodeCommand& cmd, bool first_call) {
    return mc_homing_run(cmd, first_call);
}

}  // namespace mc
