// G21: Set units to millimeters (compatibility command; MakerCore operates in mm).
#include "gcode_handlers.h"

namespace mc {

GcodeStatus mc_gcode_g21(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    return GcodeStatus::Done;
}

}  // namespace mc
