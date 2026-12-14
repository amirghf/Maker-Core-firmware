// M104: Set extruder target temperature (non-blocking). S<deg>. Without S: unchanged. T0 only.
// Target above max is clamped and logged. Returns error if heater test mode is active (mc_dbg_03_hex_arm == 1).
#include "gcode_handlers.h"
#include "heater_ex.h"
#include "temp_param.h"
#include "log.h"

namespace mc {

GcodeStatus mc_gcode_m104(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    if (mc_gcode_has_value(cmd, 'T') && (mc_gcode_int(cmd, 'T', 0) != 0)) {
        mc_log(LogLevel::Warn, "M104 invalid extruder");
        return GcodeStatus::Error;
    }
    if (mc_heater_ex_test_mode()) {
        mc_log(LogLevel::Warn, "M104 refused: heater in debug test mode");
        return GcodeStatus::Error;
    }
    if (!mc_gcode_has_value(cmd, 'S')) { return GcodeStatus::Done; }

    const int32_t want = mc_temp_c_to_x10(mc_gcode_value(cmd, 'S', 0.0f));
    const int32_t got  = mc_heater_ex_set_target_x10(want);
    if (want > got) { mc_log_value(LogLevel::Warn, "M104 target clamped (x10)", static_cast<uint32_t>(got)); }
    return GcodeStatus::Done;
}

}  // namespace mc
