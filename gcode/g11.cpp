// G11: Firmware Recover.
#include "gcode_handlers.h"
#include "fw_retract.h"

namespace mc {

GcodeStatus mc_gcode_g11(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    return mc_fw_retract_exec_g11(first_call);
}

}  // namespace mc
