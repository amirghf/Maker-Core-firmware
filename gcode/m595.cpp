// M595: Quiet mode control (S, F, A, I, J, W, R parameters).
#include "gcode_handlers.h"
#include "quiet_mode.h"
#include "host_reply.h"
#include "text_format.h"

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

    if (!has_s && !has_f && !has_a && !has_i && !has_j && !has_w && !has_r) {
        char buf[96];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
        n = mc_fmt_text(buf, cap, n, "M595 S");
        n = mc_fmt_uint32(buf, cap, n, mc_quiet_enabled_get() ? 1U : 0U);
        n = mc_fmt_text(buf, cap, n, " F");
        n = mc_fmt_uint32(buf, cap, n, mc_quiet_feed_pct_get());
        n = mc_fmt_text(buf, cap, n, " A");
        n = mc_fmt_uint32(buf, cap, n, mc_quiet_acc_pct_get());
        n = mc_fmt_text(buf, cap, n, " I");
        n = mc_fmt_uint32(buf, cap, n, mc_quiet_idle_xye_s_get());
        n = mc_fmt_text(buf, cap, n, " J");
        n = mc_fmt_uint32(buf, cap, n, mc_quiet_idle_z_s_get());
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    uint32_t s_val = 0U;
    uint32_t f_val = 0U;
    uint32_t a_val = 0U;
    uint32_t i_val = 0U;
    uint32_t j_val = 0U;

    if (has_s) {
        if (!mc_gcode_has_value(cmd, 'S')) { return GcodeStatus::Error; }
        s_val = static_cast<uint32_t>(mc_gcode_value(cmd, 'S', -1.0f));
        if ((s_val != 0U) && (s_val != 1U)) { return GcodeStatus::Error; }
    }
    if (has_f) {
        if (!mc_gcode_has_value(cmd, 'F')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'F', -1.0f);
        if ((v < static_cast<float>(MC_QUIET_PCT_MIN)) || (v > static_cast<float>(MC_QUIET_PCT_MAX))) {
            return GcodeStatus::Error;
        }
        f_val = static_cast<uint32_t>(v);
    }
    if (has_a) {
        if (!mc_gcode_has_value(cmd, 'A')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'A', -1.0f);
        if ((v < static_cast<float>(MC_QUIET_PCT_MIN)) || (v > static_cast<float>(MC_QUIET_PCT_MAX))) {
            return GcodeStatus::Error;
        }
        a_val = static_cast<uint32_t>(v);
    }
    if (has_i) {
        if (!mc_gcode_has_value(cmd, 'I')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'I', -1.0f);
        if (v < 0.0f) { return GcodeStatus::Error; }
        const uint32_t u = static_cast<uint32_t>(v);
        if ((u != 0U) && ((u < MC_IDLE_MIN_S) || (u > MC_IDLE_MAX_S))) {
            return GcodeStatus::Error;
        }
        i_val = u;
    }
    if (has_j) {
        if (!mc_gcode_has_value(cmd, 'J')) { return GcodeStatus::Error; }
        const float v = mc_gcode_value(cmd, 'J', -1.0f);
        if (v < 0.0f) { return GcodeStatus::Error; }
        const uint32_t u = static_cast<uint32_t>(v);
        if ((u != 0U) && ((u < MC_IDLE_MIN_S) || (u > MC_IDLE_MAX_S))) {
            return GcodeStatus::Error;
        }
        j_val = u;
    }

    if (has_r) {
        mc_quiet_defaults();
    }
    if (has_s) {
        mc_quiet_enabled_set(s_val != 0U);
    }
    if (has_f || has_a) {
        const uint8_t feed = has_f ? static_cast<uint8_t>(f_val) : mc_quiet_feed_pct_get();
        const uint8_t acc  = has_a ? static_cast<uint8_t>(a_val) : mc_quiet_acc_pct_get();
        (void)mc_quiet_pct_set(feed, acc);
    }
    if (has_i || has_j) {
        const uint16_t xye = has_i ? static_cast<uint16_t>(i_val) : mc_quiet_idle_xye_s_get();
        const uint16_t z   = has_j ? static_cast<uint16_t>(j_val) : mc_quiet_idle_z_s_get();
        (void)mc_quiet_idle_set(xye, z);
    }

    if (has_w) {
        if (mc_quiet_state() == 1U) {
            return GcodeStatus::Busy;
        }
        if (!mc_quiet_save_start()) {
            return GcodeStatus::Error;
        }
    }

    return GcodeStatus::Done;
}

}  // namespace mc
