// M595: Quiet mode control (steps 16.2 and 16.4)
#include "gcode_handlers.h"
#include "quiet_mode.h"
#include "host_reply.h"
#include "text_format.h"
#include <math.h>

namespace mc {

GcodeStatus mc_gcode_m595(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    const bool has_s = mc_gcode_has(cmd, 'S');
    const bool has_f = mc_gcode_has(cmd, 'F');
    const bool has_a = mc_gcode_has(cmd, 'A');
    const bool has_i = mc_gcode_has(cmd, 'I');
    const bool has_j = mc_gcode_has(cmd, 'J');
    const bool has_w = mc_gcode_has(cmd, 'W');
    const bool has_r = mc_gcode_has(cmd, 'R');

    // Report if no parameters are supplied
    if (!has_s && !has_f && !has_a && !has_i && !has_j && !has_w && !has_r) {
        char buf[96];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
        n = mc_fmt_text(buf, cap, n, "M595 S");
        n = mc_fmt_uint(buf, cap, n, mc_quiet_enabled_get() ? 1U : 0U);
        n = mc_fmt_text(buf, cap, n, " F");
        n = mc_fmt_uint(buf, cap, n, mc_quiet_feed_pct_get());
        n = mc_fmt_text(buf, cap, n, " A");
        n = mc_fmt_uint(buf, cap, n, mc_quiet_acc_pct_get());
        n = mc_fmt_text(buf, cap, n, " I");
        n = mc_fmt_uint(buf, cap, n, mc_quiet_idle_xye_s_get());
        n = mc_fmt_text(buf, cap, n, " J");
        n = mc_fmt_uint(buf, cap, n, mc_quiet_idle_z_s_get());
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    // Check if EEPROM save is requested and currently busy
    if (has_w && (mc_quiet_state() == 1U)) {
        return GcodeStatus::Busy;
    }

    uint8_t  s_val = mc_quiet_enabled_get() ? 1U : 0U;
    uint8_t  f_val = mc_quiet_feed_pct_get();
    uint8_t  a_val = mc_quiet_acc_pct_get();
    uint16_t i_val = mc_quiet_idle_xye_s_get();
    uint16_t j_val = mc_quiet_idle_z_s_get();

    if (has_s) {
        if (!mc_gcode_has_value(cmd, 'S')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'S', -1.0f);
        if (isnan(v) || ((v != 0.0f) && (v != 1.0f))) { return GcodeStatus::Error; }
        s_val = static_cast<uint8_t>(v);
    }

    if (has_f) {
        if (!mc_gcode_has_value(cmd, 'F')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'F', -1.0f);
        if (isnan(v) || (v < static_cast<float>(MC_QUIET_PCT_MIN)) || (v > static_cast<float>(MC_QUIET_PCT_MAX))) {
            return GcodeStatus::Error;
        }
        f_val = static_cast<uint8_t>(lroundf(v));
    }

    if (has_a) {
        if (!mc_gcode_has_value(cmd, 'A')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'A', -1.0f);
        if (isnan(v) || (v < static_cast<float>(MC_QUIET_PCT_MIN)) || (v > static_cast<float>(MC_QUIET_PCT_MAX))) {
            return GcodeStatus::Error;
        }
        a_val = static_cast<uint8_t>(lroundf(v));
    }

    if (has_i) {
        if (!mc_gcode_has_value(cmd, 'I')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'I', -1.0f);
        if (isnan(v) || (v < 0.0f)) { return GcodeStatus::Error; }
        const uint16_t s = static_cast<uint16_t>(lroundf(v));
        if ((s != 0U) && ((s < MC_IDLE_MIN_S) || (s > MC_IDLE_MAX_S))) { return GcodeStatus::Error; }
        i_val = s;
    }

    if (has_j) {
        if (!mc_gcode_has_value(cmd, 'J')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'J', -1.0f);
        if (isnan(v) || (v < 0.0f)) { return GcodeStatus::Error; }
        const uint16_t s = static_cast<uint16_t>(lroundf(v));
        if ((s != 0U) && ((s < MC_IDLE_MIN_S) || (s > MC_IDLE_MAX_S))) { return GcodeStatus::Error; }
        j_val = s;
    }

    // Apply validated changes
    if (has_r) {
        mc_quiet_defaults();
    }
    if (has_s) {
        mc_quiet_enabled_set(s_val != 0U);
    }
    if (has_f || has_a) {
        (void)mc_quiet_pct_set(f_val, a_val);
    }
    if (has_i || has_j) {
        (void)mc_quiet_idle_set(i_val, j_val);
    }
    if (has_w) {
        if (!mc_quiet_save_start()) {
            return GcodeStatus::Busy;
        }
    }

    return GcodeStatus::Done;
}

}  // namespace mc
