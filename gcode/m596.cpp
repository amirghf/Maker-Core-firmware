// M596: Resonance speed band configuration (step 16.3)
#include "gcode_handlers.h"
#include "quiet_mode.h"
#include "host_reply.h"
#include "text_format.h"
#include <math.h>

namespace mc {

GcodeStatus mc_gcode_m596(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    const bool has_x = mc_gcode_has(cmd, 'X');
    const bool has_y = mc_gcode_has(cmd, 'Y');
    const bool has_z = mc_gcode_has(cmd, 'Z');
    const bool has_r = mc_gcode_has(cmd, 'R');

    // Report active bands if no parameters supplied
    if (!has_x && !has_y && !has_z && !has_r) {
        bool any_active = false;
        const char axis_chars[3] = {'X', 'Y', 'Z'};

        for (uint8_t a = 0U; a < 3U; ++a) {
            for (uint8_t i = 0U; i < kQuietBandsPerAxis; ++i) {
                float lo = 0.0f, hi = 0.0f;
                if (mc_quiet_band_get(a, i, lo, hi) && (lo > 0.0f) && (hi > lo)) {
                    any_active = true;
                    char buf[96];
                    uint16_t n = 0U;
                    const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
                    n = mc_fmt_text(buf, cap, n, "M596 ");
                    buf[n++] = axis_chars[a];
                    n = mc_fmt_text(buf, cap, n, " I");
                    n = mc_fmt_uint(buf, cap, n, i);
                    n = mc_fmt_text(buf, cap, n, " L");
                    n = mc_fmt_float(buf, cap, n, lo, 2U);
                    n = mc_fmt_text(buf, cap, n, " H");
                    n = mc_fmt_float(buf, cap, n, hi, 2U);
                    mc_reply_line(buf);
                }
            }
        }

        if (!any_active) {
            mc_reply_line("M596 none");
        }
        return GcodeStatus::Done;
    }

    // Reset all bands request
    if (has_r) {
        mc_quiet_bands_clear();
        return GcodeStatus::Done;
    }

    // Setting a specific band requires exactly one axis letter (X, Y, or Z), and both L and H parameters
    uint8_t axis_count = 0U;
    uint8_t target_axis = 0U;
    if (has_x) { axis_count++; target_axis = 0U; }
    if (has_y) { axis_count++; target_axis = 1U; }
    if (has_z) { axis_count++; target_axis = 2U; }

    if (axis_count != 1U) {
        return GcodeStatus::Error;
    }

    const bool has_i = mc_gcode_has(cmd, 'I');
    const bool has_l = mc_gcode_has(cmd, 'L');
    const bool has_h = mc_gcode_has(cmd, 'H');

    if (!has_l || !has_h) {
        return GcodeStatus::Error;
    }

    uint8_t band_idx = 0U;
    if (has_i) {
        if (!mc_gcode_has_value(cmd, 'I')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'I', -1.0f);
        if (isnan(v) || (v < 0.0f) || (v >= static_cast<float>(kQuietBandsPerAxis))) {
            return GcodeStatus::Error;
        }
        band_idx = static_cast<uint8_t>(lroundf(v));
    }

    if (!mc_gcode_has_value(cmd, 'L') || !mc_gcode_has_value(cmd, 'H')) {
        return GcodeStatus::Error;
    }

    const float lo_val = mc_gcode_value(cmd, 'L', -1.0f);
    const float hi_val = mc_gcode_value(cmd, 'H', -1.0f);

    if (isnan(lo_val) || isnan(hi_val)) {
        return GcodeStatus::Error;
    }

    if (!mc_quiet_band_set(target_axis, band_idx, lo_val, hi_val)) {
        return GcodeStatus::Error;
    }

    return GcodeStatus::Done;
}

}  // namespace mc
