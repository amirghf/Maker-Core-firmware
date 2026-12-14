// M999: Full hardware reset of board (step 8.16.5).
#include "gcode_handlers.h"
#include "hal_board.h"

namespace mc {

GcodeStatus mc_gcode_m999(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    mc_system_reset();
    return GcodeStatus::Done;
}

}  // namespace mc
