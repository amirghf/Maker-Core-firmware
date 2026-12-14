// M110 N<num>: Sets last line number to N. Without N: noop.
// Note: Format like "N100 M110*34" is handled by line_check before reaching here.
#include "gcode_handlers.h"
#include "line_check.h"
#include "../core/heat_recover.h"

namespace mc {

GcodeStatus mc_gcode_m110(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    if (mc_gcode_has_value(cmd, 'N')) {
        mc_line_set_last_number(mc_gcode_int(cmd, 'N', 0));
    }
    mc_hrec_reset_count();
    return GcodeStatus::Done;
}

}  // namespace mc
