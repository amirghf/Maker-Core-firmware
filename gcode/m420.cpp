// M420: وضعیت و تنظیمات مش بستر (بند ۱۴.۳).
#include "gcode_handlers.h"
#include "bed_mesh.h"
#include "host_reply.h"
#include "text_format.h"
#include <cmath>

extern "C" {
extern volatile uint32_t mc_dbg_603_ml_refused;
}

namespace mc {

GcodeStatus mc_gcode_m420(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    const bool has_s = mc_gcode_has(cmd, 'S');
    const bool has_z = mc_gcode_has(cmd, 'Z');

    if (!has_s && !has_z) {
        char buf[96];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));

        if (!mc_mesh_valid_get()) {
            n = mc_fmt_text(buf, cap, n, "Mesh:NONE");
        } else {
            n = mc_fmt_text(buf, cap, n, mc_mesh_enabled_get() ? "Mesh:ON" : "Mesh:OFF");
            n = mc_fmt_text(buf, cap, n, " Fade:");
            n = mc_fmt_float(buf, cap, n, mc_mesh_fade_get(), 2U);
            n = mc_fmt_text(buf, cap, n, " Points:");
            n = mc_fmt_uint(buf, cap, n, mc_mesh_nx_get());
            n = mc_fmt_text(buf, cap, n, "x");
            n = mc_fmt_uint(buf, cap, n, mc_mesh_ny_get());
        }
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    if (has_s) {
        if (!mc_gcode_has_value(cmd, 'S')) {
            mc_dbg_603_ml_refused++;
            mc_reply_error("Invalid S parameter");
            return GcodeStatus::Error;
        }
        const float s_float = mc_gcode_value(cmd, 'S', -1.0f);
        if (std::isnan(s_float) || ((s_float != 0.0f) && (s_float != 1.0f))) {
            mc_dbg_603_ml_refused++;
            mc_reply_error("S out of range");
            return GcodeStatus::Error;
        }
        const bool enable = (s_float != 0.0f);
        if (enable && !mc_mesh_valid_get()) {
            mc_dbg_603_ml_refused++;
            mc_reply_error("No valid mesh");
            return GcodeStatus::Error;
        }
        mc_mesh_enabled_set(enable);
    }

    if (has_z) {
        if (!mc_gcode_has_value(cmd, 'Z')) {
            mc_dbg_603_ml_refused++;
            mc_reply_error("Invalid Z parameter");
            return GcodeStatus::Error;
        }
        const float fade_val = mc_gcode_value(cmd, 'Z', -1.0f);
        if (std::isnan(fade_val) || (fade_val < 0.0f) || (fade_val > 100.0f)) {
            mc_dbg_603_ml_refused++;
            mc_reply_error("Z out of range");
            return GcodeStatus::Error;
        }
        (void)mc_mesh_fade_set(fade_val);
    }

    mc_reply_ok();
    return GcodeStatus::Done;
}

}  // namespace mc
