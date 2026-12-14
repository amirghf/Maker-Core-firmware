// M31: Report print elapsed time (step 12.6).
#include "gcode_handlers.h"
#include "sd_print.h"
#include "host_reply.h"
#include <stdio.h>

namespace mc {

GcodeStatus mc_gcode_m31(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;

    const uint32_t elapsed_s = mc_sdprint_elapsed_s();
    const uint32_t min = elapsed_s / 60U;
    const uint32_t sec = elapsed_s % 60U;

    char line[40];
    snprintf(line, sizeof(line), "%lu min, %lu sec",
             static_cast<unsigned long>(min),
             static_cast<unsigned long>(sec));
    mc_reply_line(line);
    return GcodeStatus::Done;
}

}  // namespace mc
