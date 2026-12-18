// G20: Set units to inches (not supported).
#include "gcode_handlers.h"
#include "host_reply.h"
#include "log.h"

namespace mc {

GcodeStatus mc_gcode_g20(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    mc_log(LogLevel::Warn, "G20 refused: inch mode not supported");
    mc_reply_line("Error:Inch mode (G20) is not supported");
    return GcodeStatus::Error;
}

}  // namespace mc
