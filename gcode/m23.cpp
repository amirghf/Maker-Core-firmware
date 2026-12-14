// M23: Select SD file for printing (step 12.3). M23 <filename>
#include "gcode_handlers.h"
#include "hal_fs.h"
#include "sd_print.h"
#include "host_reply.h"
#include <stdio.h>

namespace mc {

GcodeStatus mc_gcode_m23(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    const char* filename = mc_gcode_args(cmd);
    if ((filename == nullptr) || (filename[0] == '\0')) {
        mc_reply_error("No file name");
        return GcodeStatus::DoneReplied;
    }

    if (!mc_fs_is_mounted(FsVolume::Sd)) {
        mc_reply_error("No SD card");
        return GcodeStatus::DoneReplied;
    }

    if (!mc_sdprint_select(FsVolume::Sd, filename)) {
        mc_reply_error("Cannot open file");
        return GcodeStatus::DoneReplied;
    }

    char line[128];
    snprintf(line, sizeof(line), "File opened: %s Size: %lu",
             mc_sdprint_name(), static_cast<unsigned long>(mc_sdprint_size()));
    mc_reply_line(line);
    mc_reply_line("File selected");
    return GcodeStatus::Done;
}

}  // namespace mc
