// G17: Select XY plane for arc moves (default/only supported plane).
#include "gcode_handlers.h"

namespace mc {

GcodeStatus mc_gcode_g17(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    return GcodeStatus::Done;
}

}  // namespace mc
