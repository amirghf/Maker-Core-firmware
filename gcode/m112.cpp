// M112: Full emergency stop (step 10.14).
#include "gcode_handlers.h"
#include "error.h"

extern "C" {
volatile uint32_t mc_dbg_485_estop_cnt = 0U;  // Read-only: Count of executed M112 commands (step 10.14)
}

namespace mc {

GcodeStatus mc_gcode_m112(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    mc_dbg_485_estop_cnt = mc_dbg_485_estop_cnt + 1U;
    mc_kill(ErrorCode::EmergencyStop);
    return GcodeStatus::Done;
}

}  // namespace mc
