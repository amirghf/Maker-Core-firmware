// M81: Power Off (turns off heaters, fan, and disables motors). Does not abort queued moves.
#include "gcode_handlers.h"
#include "machine_state.h"
#include "heater_ex.h"
#include "heater_bed.h"
#include "output_pwm.h"
#include "stepper_out.h"

namespace mc {

GcodeStatus mc_gcode_m81(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;
    if (mc_motion_busy()) {
        return GcodeStatus::Busy;
    }
    (void)mc_heater_ex_set_target_x10(0);
    (void)mc_heater_bed_set_target_x10(0);
    mc_fan_set(0);
    mc_motor_disable_all();
    return GcodeStatus::Done;
}

}  // namespace mc
