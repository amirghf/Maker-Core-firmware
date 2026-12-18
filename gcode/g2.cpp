// G2 and G3: Controlled arc moves (CW and CCW).
#include "gcode_handlers.h"
#include "arc.h"

namespace mc {

GcodeStatus mc_gcode_g2(const GcodeCommand& cmd, bool first_call) {
    return mc_arc_run(cmd, first_call, true);
}

GcodeStatus mc_gcode_g3(const GcodeCommand& cmd, bool first_call) {
    return mc_arc_run(cmd, first_call, false);
}

}  // namespace mc
