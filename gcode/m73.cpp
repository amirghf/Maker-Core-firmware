// M73: Set print progress percent and time remaining (step 12.6). M73 P<درصد> R<دقیقه>
#include "gcode_handlers.h"
#include "sd_print.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m73(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    const bool has_p = mc_gcode_has_value(cmd, 'P');
    const bool has_r = mc_gcode_has_value(cmd, 'R');

    if (!has_p && !has_r) {
        mc_reply_error("M73 missing parameters");
        return GcodeStatus::DoneReplied;
    }

    int32_t p = -1;
    int32_t r = -1;

    if (has_p) {
        p = mc_gcode_int(cmd, 'P', -1);
        if ((p < 0) || (p > 100)) {
            mc_reply_error("Invalid P value");
            return GcodeStatus::DoneReplied;
        }
    }

    if (has_r) {
        r = mc_gcode_int(cmd, 'R', -1);
        if (r < 0) {
            mc_reply_error("Invalid R value");
            return GcodeStatus::DoneReplied;
        }
    }

    mc_sdprint_set_progress(p, r);
    return GcodeStatus::Done;
}

}  // namespace mc
