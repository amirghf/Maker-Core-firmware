// M290: بیبی‌استپ و آفست Z زنده (بند ۱۴.۵).
#include "gcode_handlers.h"
#include "zcomp.h"
#include "probe.h"
#include "motion_queue.h"
#include "motion_cmd.h"
#include "machine_state.h"
#include "homing.h"
#include "print_state.h"
#include "host_reply.h"
#include "text_format.h"
#include "error.h"
#include <cmath>

extern "C" {
extern volatile uint32_t mc_dbg_616_bs_refused;
}

namespace mc {

GcodeStatus mc_gcode_m290(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;

    const bool has_z = mc_gcode_has(cmd, 'Z');
    const bool has_r = mc_gcode_has(cmd, 'R');
    const bool has_p = mc_gcode_has(cmd, 'P');

    if (!has_z && !has_r && !has_p) {
        char buf[64];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));

        n = mc_fmt_text(buf, cap, n, "Babystep Z:");
        n = mc_fmt_float(buf, cap, n, mc_zcomp_baby_get(), 2U);
        mc_reply_line(buf);
        return GcodeStatus::Done;
    }

    if (has_r) {
        mc_zcomp_baby_reset();
        mc_reply_ok();
        return GcodeStatus::Done;
    }

    if (has_p) {
        if (!mc_gcode_has_value(cmd, 'P')) {
            mc_dbg_616_bs_refused++;
            mc_reply_error("M290: Invalid P parameter");
            return GcodeStatus::Error;
        }
        const float p_val = mc_gcode_value(cmd, 'P', 0.0f);
        if (p_val == 1.0f) {
            if (!mc_zcomp_baby_commit_to_probe()) {
                mc_reply_error("M290 P1: Commit failed");
                return GcodeStatus::Error;
            }
            mc_reply_ok();
            return GcodeStatus::Done;
        }
    }

    if (has_z) {
        if (!mc_gcode_has_value(cmd, 'Z')) {
            mc_dbg_616_bs_refused++;
            mc_reply_error("M290: Invalid Z parameter");
            return GcodeStatus::Error;
        }
        const float delta_z = mc_gcode_value(cmd, 'Z', 0.0f);
        if (std::isnan(delta_z) || (std::abs(delta_z) > 0.50f)) {
            mc_dbg_616_bs_refused++;
            mc_reply_error("M290: Z delta out of range");
            return GcodeStatus::Error;
        }

        if (!mc_zcomp_baby_add(delta_z)) {
            mc_reply_error("M290: Total babystep limit exceeded");
            return GcodeStatus::Error;
        }

        // اگر دستگاه بیکار است و محورها هوم شده‌اند، یک حرکت Z کند بده تا نازل فوراً جا‌به‌جا شود
        if (!mc_mq_busy() && !mc_print_active() && ((mc_homing_homed_mask() & 7U) == 7U) && !mc_is_killed()) {
            const float cur_x = mc_position_get(0U);
            const float cur_y = mc_position_get(1U);
            const float cur_z = mc_position_get(2U);
            GcodeCommand g0_cmd = {};
            g0_cmd.letter = 'G';
            g0_cmd.number = 0U;
            g0_cmd.sub = -1;
            g0_cmd.params[0] = { 'X', true, cur_x };
            g0_cmd.params[1] = { 'Y', true, cur_y };
            g0_cmd.params[2] = { 'Z', true, cur_z };
            g0_cmd.params[3] = { 'F', true, MC_BABY_IDLE_FEED_MM_MIN };
            g0_cmd.param_count = 4U;
            (void)mc_gmove_run(g0_cmd, true);
        }

        mc_reply_ok();
        return GcodeStatus::Done;
    }

    mc_dbg_616_bs_refused++;
    mc_reply_error("M290: Invalid parameters");
    return GcodeStatus::Error;
}

}  // namespace mc
