// M593: تنظیم و گزارش Input Shaping (بند ۱۴.۴).
#include "gcode_handlers.h"
#include "input_shaper.h"
#include "motion_queue.h"
#include "step_gen.h"
#include "host_reply.h"
#include "text_format.h"
#include <cmath>

extern "C" {
extern volatile uint32_t mc_dbg_610_is_overflow;
}

namespace mc {

GcodeStatus mc_gcode_m593(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    const bool has_x = mc_gcode_has(cmd, 'X');
    const bool has_y = mc_gcode_has(cmd, 'Y');
    const bool has_f = mc_gcode_has(cmd, 'F');

    if (!has_x && !has_y && !has_f) {
        char buf[96];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));

        const float fx = mc_shaper_freq_get(0U);
        const float fy = mc_shaper_freq_get(1U);
        const float zx = mc_shaper_zeta_get(0U);
        const float zy = mc_shaper_zeta_get(1U);

        if ((fx == 0.0f) && (fy == 0.0f)) {
            n = mc_fmt_text(buf, cap, n, "Input Shaping: OFF");
        } else {
            n = mc_fmt_text(buf, cap, n, "X F:");
            n = mc_fmt_float(buf, cap, n, fx, 1U);
            n = mc_fmt_text(buf, cap, n, " D:");
            n = mc_fmt_float(buf, cap, n, zx, 2U);
            n = mc_fmt_text(buf, cap, n, " | Y F:");
            n = mc_fmt_float(buf, cap, n, fy, 1U);
            n = mc_fmt_text(buf, cap, n, " D:");
            n = mc_fmt_float(buf, cap, n, zy, 2U);
        }
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    if (mc_mq_busy() || mc_stepgen_busy()) {
        mc_dbg_610_is_overflow++;
        mc_reply_error("M593: Motion busy");
        return GcodeStatus::Error;
    }

    if (!has_f || !mc_gcode_has_value(cmd, 'F')) {
        mc_dbg_610_is_overflow++;
        mc_reply_error("M593: Missing F parameter");
        return GcodeStatus::Error;
    }

    const float freq_val = mc_gcode_value(cmd, 'F', -1.0f);
    if (std::isnan(freq_val) || ((freq_val != 0.0f) && ((freq_val < MC_SHAPER_F_MIN_HZ) || (freq_val > MC_SHAPER_F_MAX_HZ)))) {
        mc_dbg_610_is_overflow++;
        mc_reply_error("M593: F out of range");
        return GcodeStatus::Error;
    }

    float zeta_val = MC_SHAPER_ZETA_DEFAULT;
    if (mc_gcode_has(cmd, 'D')) {
        if (!mc_gcode_has_value(cmd, 'D')) {
            mc_dbg_610_is_overflow++;
            mc_reply_error("M593: Invalid D parameter");
            return GcodeStatus::Error;
        }
        zeta_val = mc_gcode_value(cmd, 'D', -1.0f);
        if (std::isnan(zeta_val) || (zeta_val < 0.0f) || (zeta_val > 0.50f)) {
            mc_dbg_610_is_overflow++;
            mc_reply_error("M593: D out of range");
            return GcodeStatus::Error;
        }
    }

    bool set_x = has_x;
    bool set_y = has_y;
    if (!has_x && !has_y) {
        set_x = true;
        set_y = true;
    }

    if (set_x) { (void)mc_shaper_set(0U, freq_val, zeta_val); }
    if (set_y) { (void)mc_shaper_set(1U, freq_val, zeta_val); }

    mc_reply_ok();
    return GcodeStatus::Done;
}

}  // namespace mc
