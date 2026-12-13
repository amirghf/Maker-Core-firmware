// M900: تنظیم و گزارش Linear Advance (بند ۱۴.۱).
#include "gcode_handlers.h"
#include "linear_advance.h"
#include "host_reply.h"
#include "text_format.h"
#include <cmath>

extern "C" {
extern volatile uint32_t mc_dbg_586_la_clamp_cnt;
}

namespace mc {

GcodeStatus mc_gcode_m900(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    if (mc_gcode_has(cmd, 'K')) {
        if (!mc_gcode_has_value(cmd, 'K')) {
            mc_dbg_586_la_clamp_cnt++;
            mc_reply_error("Invalid K parameter");
            return GcodeStatus::Error;
        }
        const float k_val = mc_gcode_value(cmd, 'K', -1.0f);
        if (std::isnan(k_val) || (k_val < 0.0f) || (k_val > MC_LA_K_MAX)) {
            mc_dbg_586_la_clamp_cnt++;
            mc_reply_error("K out of range");
            return GcodeStatus::Error;
        }
        (void)mc_la_k_set(k_val);
        mc_reply_ok();
        return GcodeStatus::Done;
    }

    // بدون پارامتر: گزارش K فعلی
    char buf[64];
    uint16_t n = 0U;
    const uint16_t cap = static_cast<uint16_t>(sizeof(buf));

    n = mc_fmt_text(buf, cap, n, "Advance K:");
    n = mc_fmt_float(buf, cap, n, mc_la_k_get(), 3U);
    mc_reply_line(buf);
    return GcodeStatus::Done;
}

}  // namespace mc
