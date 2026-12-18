// M200: Set Filament Diameter / Volumetric Extrusion (not supported).
#include "gcode_handlers.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m200(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    if (!mc_gcode_has(cmd, 'D')) {
        return GcodeStatus::Done;
    }
    const float d = mc_gcode_value(cmd, 'D', 0.0f);
    if (d == 0.0f) {
        return GcodeStatus::Done;
    }
    mc_reply_line("Error:Volumetric extrusion is not supported");
    return GcodeStatus::Error;
}

}  // namespace mc
