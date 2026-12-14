// M109: Set extruder target and wait. S<deg>: heat-up only (reaching or exceeding target considered done).
// R<deg>: heat-up or cool-down. Without S/R: noop. Target 0 (after clamp): turns off heater and completes instantly.
// "Reached" means 10s continuously within +-1 C window (temp_wait.h). Reports temp every 1s while waiting.
#include "gcode_handlers.h"
#include "heater_ex.h"
#include "temp_wait.h"
#include "temp_param.h"
#include "log.h"

namespace mc {

GcodeStatus mc_gcode_m109(const GcodeCommand& cmd, bool first_call) {
    if (first_call) {
        if (mc_gcode_has_value(cmd, 'T') && (mc_gcode_int(cmd, 'T', 0) != 0)) {
            mc_log(LogLevel::Warn, "M109 invalid extruder");
            return GcodeStatus::Error;
        }
        if (mc_heater_ex_test_mode()) {
            mc_log(LogLevel::Warn, "M109 refused: heater in debug test mode");
            return GcodeStatus::Error;
        }
        bool cool = false;
        char key = 'S';
        if (mc_gcode_has_value(cmd, 'S')) {
            key = 'S';
        } else if (mc_gcode_has_value(cmd, 'R')) {
            key = 'R';
            cool = true;
        } else {
            return GcodeStatus::Done;
        }
        const int32_t got = mc_heater_ex_set_target_x10(mc_temp_c_to_x10(mc_gcode_value(cmd, key, 0.0f)));
        if (got <= 0) { return GcodeStatus::Done; }
        mc_temp_wait_begin(WaitHeater::Extruder, got, cool);
    }
    return mc_temp_wait_poll() ? GcodeStatus::Done : GcodeStatus::Busy;
}

}  // namespace mc
