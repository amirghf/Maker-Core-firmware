// M80: ATX Power On (compatibility command; hardware power control not fitted).
#include "gcode_handlers.h"

namespace mc {

GcodeStatus mc_gcode_m80(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    return GcodeStatus::Done;
}

}  // namespace mc
