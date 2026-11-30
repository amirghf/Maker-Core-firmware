// M524: لغو و توقف کامل چاپ از فایل (بند ۱۲.۵).
#include "gcode_handlers.h"
#include "sd_print.h"
#include "quick_stop.h"
#include "host_reply.h"

extern "C" {
volatile uint32_t mc_dbg_532_sdp_stop_cnt;
}

namespace mc {

GcodeStatus mc_gcode_m524(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;

    if (mc_sdprint_active()) {
        mc_dbg_532_sdp_stop_cnt = mc_dbg_532_sdp_stop_cnt + 1U;
        mc_quick_stop();
        return GcodeStatus::Done;
    }

    mc_reply_error("Not printing");
    return GcodeStatus::DoneReplied;
}

}  // namespace mc
