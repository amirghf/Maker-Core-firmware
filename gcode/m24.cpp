// M24: شروع یا ادامه چاپ از فایل (بند ۱۲.۳).
#include "gcode_handlers.h"
#include "sd_print.h"
#include "error.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m24(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;

    if (mc_is_killed()) {
        mc_reply_error("Printer killed");
        return GcodeStatus::DoneReplied;
    }

    const SdPrintState state = mc_sdprint_state();
    if ((state == SdPrintState::Selected) || (state == SdPrintState::Paused)) {
        if (!mc_sdprint_start()) {
            mc_reply_error("Cannot start print");
            return GcodeStatus::DoneReplied;
        }
        return GcodeStatus::Done;
    } else if (state == SdPrintState::Printing) {
        return GcodeStatus::Done;
    }

    mc_reply_error("No file selected");
    return GcodeStatus::DoneReplied;
}

}  // namespace mc
