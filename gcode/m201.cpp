// M201: Set maximum acceleration for axes (mm/s2). Accepted for slicer compatibility, ignored.
#include "gcode_handlers.h"
#include "motion_limits.h"
#include "log.h"
#include <cmath>

namespace mc {

GcodeStatus mc_gcode_m201(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    if (cmd.param_count == 0U) {
        mc_mlim_note_refused();
        return GcodeStatus::Error;
    }

    for (uint8_t i = 0U; i < cmd.param_count; ++i) {
        const GcodeParam& param = cmd.params[i];
        const char l = param.letter;

        if ((l != 'X') && (l != 'Y') && (l != 'Z') && (l != 'E')) {
            mc_mlim_note_refused();
            return GcodeStatus::Error;
        }

        if (!param.has_value) {
            mc_mlim_note_refused();
            return GcodeStatus::Error;
        }

        const float val = param.value;
        if (std::isnan(val) || (val < kMlimMinAccMmS2) || (val > kMlimMaxAccMmS2)) {
            mc_mlim_note_refused();
            return GcodeStatus::Error;
        }
    }

    mc_log(LogLevel::Warn, "M201 accepted but ignored: acceleration is set per move type (use M204)");
    return GcodeStatus::Done;
}

}  // namespace mc
