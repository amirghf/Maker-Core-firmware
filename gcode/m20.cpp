// M20: فهرست فایل‌های کارت SD (بند ۱۲.۲).
#include "gcode_handlers.h"
#include "hal_fs.h"
#include "hal_sd.h"
#include "host_reply.h"
#include <stdio.h>

namespace mc {

GcodeStatus mc_gcode_m20(const GcodeCommand& cmd, bool first_call) {
    (void)cmd;

    if (first_call) {
        if (!mc_sd_hw_card_present() || !mc_fs_is_mounted(FsVolume::Sd)) {
            mc_reply_error("No SD card");
            return GcodeStatus::DoneReplied;
        }
        if (!mc_fs_dir_open(FsVolume::Sd)) {
            mc_reply_error("Cannot open SD root");
            return GcodeStatus::DoneReplied;
        }
        mc_reply_line("Begin file list");
    }

    char name[64];
    uint32_t size = 0U;
    bool is_dir = false;

    if (mc_fs_dir_next(name, sizeof(name), &size, &is_dir)) {
        char line[96];
        if (is_dir) {
            snprintf(line, sizeof(line), "%s/", name);
        } else {
            snprintf(line, sizeof(line), "%s %lu", name, static_cast<unsigned long>(size));
        }
        mc_reply_line(line);
        return GcodeStatus::Busy;
    }

    mc_fs_dir_close();
    mc_reply_line("End file list");
    return GcodeStatus::Done;
}

}  // namespace mc
