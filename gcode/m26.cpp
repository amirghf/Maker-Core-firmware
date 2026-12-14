// M26: Set SD file position (step 12.3). M26 S<byte_offset>
#include "gcode_handlers.h"
#include "sd_print.h"
#include "host_reply.h"

namespace mc {

GcodeStatus mc_gcode_m26(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    if (mc_sdprint_state() != SdPrintState::Selected) {
        mc_reply_error("Cannot seek: file not selected or printing");
        return GcodeStatus::DoneReplied;
    }

    if (!mc_gcode_has_value(cmd, 'S')) {
        mc_reply_error("M26 missing S parameter");
        return GcodeStatus::DoneReplied;
    }

    const float s_val = mc_gcode_value(cmd, 'S', 0.0f);
    if (s_val < 0.0f) {
        mc_reply_error("Invalid S position");
        return GcodeStatus::DoneReplied;
    }

    const uint32_t pos = static_cast<uint32_t>(s_val);
    if (!mc_sdprint_seek(pos)) {
        mc_reply_error("Seek failed");
        return GcodeStatus::DoneReplied;
    }

    return GcodeStatus::Done;
}

}  // namespace mc
