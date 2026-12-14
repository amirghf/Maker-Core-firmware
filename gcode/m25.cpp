// M25: Pause SD print (step 12.5).
#include "gcode_handlers.h"
#include "sd_print.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m25(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;

    const SdPrintState state = mc_sdprint_state();
    if (state == SdPrintState::Printing) {
        (void)mc_sdprint_pause();
        return GcodeStatus::Done;
    } else if (state == SdPrintState::Paused) {
        return GcodeStatus::Done;
    }

    mc_reply_error("Not printing");
    return GcodeStatus::DoneReplied;
}

}  // namespace mc
