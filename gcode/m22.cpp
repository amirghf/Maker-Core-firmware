// M22: آزادسازی (ان‌مانت) کارت SD (بند ۱۲.۲).
#include "gcode_handlers.h"
#include "hal_fs.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m22(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;

    mc_fs_user_release(FsVolume::Sd);
    return GcodeStatus::Done;
}

}  // namespace mc
