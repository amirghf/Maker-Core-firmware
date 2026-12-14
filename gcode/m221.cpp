// M221: Set and report extrusion flow percentage (step 11.3). M221 [S<درصد>]
// Allowed range for S: 10 to 200 percent. Default 100.
// Without S: prints Flow:100%
#include "gcode_handlers.h"
#include "motion_cmd.h"
#include "host_reply.h"
#include "text_format.h"
#include "../config/mc_config.h"
#include <cmath>

namespace mc {

GcodeStatus mc_gcode_m221(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    if (!mc_gcode_has(cmd, 'S')) {
        char buf[48];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
        n = mc_fmt_text(buf, cap, n, "Flow:");
        n = mc_fmt_uint(buf, cap, n, mc_motion_flow_factor_get());
        n = mc_fmt_text(buf, cap, n, "%");
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    if (!mc_gcode_has_value(cmd, 'S')) {
        mc_reply_error("M221: missing S value");
        return GcodeStatus::Error;
    }

    const float s_val = mc_gcode_value(cmd, 'S', -1.0f);
    if (std::isnan(s_val) || (s_val < static_cast<float>(MC_FLOW_FACTOR_MIN_PCT)) ||
        (s_val > static_cast<float>(MC_FLOW_FACTOR_MAX_PCT))) {
        mc_reply_error("M221: flow factor out of range (10-200)");
        return GcodeStatus::Error;
    }

    const uint32_t pct = static_cast<uint32_t>(std::lround(s_val));
    if (!mc_motion_flow_factor_set(pct)) {
        mc_reply_error("M221: flow factor set failed");
        return GcodeStatus::Error;
    }

    return GcodeStatus::Done;
}

}  // namespace mc
