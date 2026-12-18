// G10: Firmware Retract.
#include "gcode_handlers.h"
#include "fw_retract.h"

namespace mc {

GcodeStatus mc_gcode_g10(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    return mc_fw_retract_exec_g10(first_call);
}

}  // namespace mc
