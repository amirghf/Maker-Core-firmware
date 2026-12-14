// M27: Report SD print progress (step 12.3). M27 [S<ثانیه>]
#include "gcode_handlers.h"
#include "sd_print.h"
#include "host_reply.h"
#include <stdio.h>

namespace mc {

GcodeStatus mc_gcode_m27(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    if (mc_gcode_has_value(cmd, 'S')) {
        int32_t s = mc_gcode_int(cmd, 'S', 0);
        if (s < 0) { s = 0; }
        mc_sdprint_set_m27_interval(static_cast<uint16_t>(s));
    }

    char line[80];
    if (mc_sdprint_active()) {
        snprintf(line, sizeof(line), "SD printing byte %lu/%lu",
                 static_cast<unsigned long>(mc_sdprint_pos()),
                 static_cast<unsigned long>(mc_sdprint_size()));
    } else {
        snprintf(line, sizeof(line), "Not SD printing");
    }
    mc_reply_line(line);
    return GcodeStatus::Done;
}

}  // namespace mc
