// M21: Initialize and mount SD card (step 12.2).
#include "gcode_handlers.h"
#include "hal_sd.h"
#include "hal_fs.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m21(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;
    (void)first_call;

    if (!mc_sd_hw_card_present()) {
        mc_reply_error("No SD card");
        return GcodeStatus::DoneReplied;
    }

    if (!mc_sd_hw_ready()) {
        return GcodeStatus::Busy;
    }

    if (!mc_fs_is_mounted(FsVolume::Sd)) {
        mc_fs_mount_reset_retry();
        if (!mc_fs_mount(FsVolume::Sd)) {
            mc_reply_error("SD init fail");
            return GcodeStatus::DoneReplied;
        }
    }

    mc_reply_line("SD card ok");
    return GcodeStatus::Done;
}

}  // namespace mc
