// M207: Set Firmware Retract Length and Feedrate.
#include "gcode_handlers.h"
#include "fw_retract.h"
#include "host_reply.h"
#include "text_format.h"
#include "log.h"

namespace mc {

GcodeStatus mc_gcode_m207(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    const bool has_s = mc_gcode_has(cmd, 'S');
    const bool has_f = mc_gcode_has(cmd, 'F');
    const bool has_z = mc_gcode_has(cmd, 'Z');

    if (has_z) {
        mc_log(LogLevel::Warn, "M207 Z-hop is not supported");
    }

    for (uint8_t i = 0U; i < cmd.param_count; ++i) {
        const char l = cmd.params[i].letter;
        if ((l != 'S') && (l != 'F') && (l != 'Z')) {
            return GcodeStatus::Error;
        }
    }

    if (!has_s && !has_f) {
        char buf[64];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
        n = mc_fmt_text(buf, cap, n, "M207 S");
        n = mc_fmt_float(buf, cap, n, mc_fw_retract_length_get(), 2U);
        n = mc_fmt_text(buf, cap, n, " F");
        n = mc_fmt_float(buf, cap, n, mc_fw_retract_feed_get(), 2U);
        n = mc_fmt_text(buf, cap, n, " Z0.00");
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    if (has_s) {
        if (!mc_gcode_has_value(cmd, 'S')) { return GcodeStatus::Error; }
        const float s_val = mc_gcode_value(cmd, 'S', 0.0f);
        if (!mc_fw_retract_length_set(s_val)) { return GcodeStatus::Error; }
    }

    if (has_f) {
        if (!mc_gcode_has_value(cmd, 'F')) { return GcodeStatus::Error; }
        const float f_val = mc_gcode_value(cmd, 'F', 0.0f);
        if (!mc_fw_retract_feed_set(f_val)) { return GcodeStatus::Error; }
    }

    return GcodeStatus::Done;
}

}  // namespace mc
