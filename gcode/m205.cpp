// M205: Advanced motion settings (J = junction deviation mm, S = min feedrate mm/s, C = S-curve 0|1).
#include "gcode_handlers.h"
#include "motion_limits.h"
#include "planner.h"
#include "scurve.h"
#include "host_reply.h"
#include "text_format.h"
#include <cmath>

namespace mc {

GcodeStatus mc_gcode_m205(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    const bool has_j = mc_gcode_has(cmd, 'J');
    const bool has_s = mc_gcode_has(cmd, 'S');
    const bool has_c = mc_gcode_has(cmd, 'C');

    if (!has_j && !has_s && !has_c) {
        char buf[96];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
        n = mc_fmt_text(buf, cap, n, "M205 S");
        n = mc_fmt_float(buf, cap, n, mc_mlim_minfeed_get(), 2U);
        n = mc_fmt_text(buf, cap, n, " J");
        n = mc_fmt_float(buf, cap, n, static_cast<float>(mc_plan_jd_get()) / 1000.0f, 3U);
        n = mc_fmt_text(buf, cap, n, mc_scurve_enabled_get() ? " C1" : " C0");
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    uint32_t j_um = 0U;
    float    s_val = 0.0f;
    uint8_t  c_val = 0U;

    if (has_c) {
        if (!mc_gcode_has_value(cmd, 'C')) { mc_mlim_note_refused(); return GcodeStatus::Error; }
        const float c_float = mc_gcode_value(cmd, 'C', -1.0f);
        if (std::isnan(c_float) || ((c_float != 0.0f) && (c_float != 1.0f))) {
            mc_mlim_note_refused();
            return GcodeStatus::Error;
        }
        c_val = static_cast<uint8_t>(c_float);
    }

    if (has_j) {
        if (!mc_gcode_has_value(cmd, 'J')) { mc_mlim_note_refused(); return GcodeStatus::Error; }
        const float j_val = mc_gcode_value(cmd, 'J', 0.0f);
        if (std::isnan(j_val) || (j_val < 0.001f) || (j_val > 5.0f)) { mc_mlim_note_refused(); return GcodeStatus::Error; }
        j_um = static_cast<uint32_t>(lroundf(j_val * 1000.0f));
        if ((j_um < kPlanMinJunctionUm) || (j_um > kPlanMaxJunctionUm)) { mc_mlim_note_refused(); return GcodeStatus::Error; }
    }

    if (has_s) {
        if (!mc_gcode_has_value(cmd, 'S')) { mc_mlim_note_refused(); return GcodeStatus::Error; }
        s_val = mc_gcode_value(cmd, 'S', 0.0f);
        if (std::isnan(s_val) || (s_val < kMlimMinMinFeedMmS) || (s_val > kMlimMaxMinFeedMmS)) { mc_mlim_note_refused(); return GcodeStatus::Error; }
    }

    if (has_c) { mc_scurve_enabled_set(c_val != 0U); }
    if (has_j) { (void)mc_plan_jd_set(j_um); }
    if (has_s) { (void)mc_mlim_minfeed_set(s_val); }

    return GcodeStatus::Done;
}

}  // namespace mc
