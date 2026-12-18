// Arc moves G2 (clockwise) and G3 (counter-clockwise) in XY plane.
#include "arc.h"
#include "error.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "motion_cmd.h"
#include "planner.h"
#include "host_reply.h"
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_665_arc_seg_total = 0; // Read-only: total segments of last arc move
volatile uint32_t mc_dbg_666_arc_status    = 0; // Read-only: 0 = idle, 1 = running, 2 = completed, 3 = refused (param), 4 = refused (motion/softlimit)
extern volatile uint32_t mc_dbg_80_mv_arm;
}

namespace mc {
namespace {

constexpr float kPi = 3.14159265358979323846f;

struct ArcCtx {
    bool     active;
    bool     seg_in_progress;
    uint32_t current_seg;
    uint32_t total_segs;
    float    cx, cy;
    float    radius;
    float    theta_start;
    float    d_angle;
    float    cos_a, sin_a;
    float    rx, ry;
    float    start_pos[4];
    float    target_pos[4];
    float    f_val;
    bool     has_f;
    bool     saved_rel;
};

ArcCtx g_arc = {};

void clear_arc_state() {
    g_arc.active          = false;
    g_arc.seg_in_progress = false;
    g_arc.current_seg     = 0;
    g_arc.total_segs       = 0;
}

}  // namespace

void mc_arc_abort() {
    clear_arc_state();
    mc_dbg_666_arc_status = 0U;
}

GcodeStatus mc_arc_run(const GcodeCommand& cmd, bool first_call, bool is_cw) {
    if (first_call) {
        mc_arc_abort();

        if (mc_is_killed() || (mc_dbg_80_mv_arm != 1U)) {
            mc_dbg_666_arc_status = 4U;
            return GcodeStatus::Error;
        }

        if (mc_gcode_has(cmd, 'P')) {
            const int32_t p_val = mc_gcode_int(cmd, 'P', 1);
            if (p_val > 1) {
                mc_reply_line("Error:Arc P turns above 1 not supported");
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
        }

        float f_val = 0.0f;
        const bool has_f = mc_gcode_has(cmd, 'F');
        if (has_f) {
            if (!mc_gcode_has_value(cmd, 'F')) {
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
            f_val = mc_gcode_value(cmd, 'F', 0.0f);
            if (isnan(f_val) || !((f_val >= kModeMinFeedMmMin) && (f_val <= kModeMaxFeedMmMin))) {
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
        }

        const float x0 = mc_position_get(0U);
        const float y0 = mc_position_get(1U);
        const float z0 = mc_position_get(2U);
        const float e0 = mc_position_get(3U);

        const bool rel_xyz = mc_mode_relative_get();
        const bool rel_e   = mc_mode_e_relative_get();

        const float xt = mc_gcode_has(cmd, 'X') ? (rel_xyz ? (x0 + mc_gcode_value(cmd, 'X', 0.0f)) : mc_gcode_value(cmd, 'X', x0)) : x0;
        const float yt = mc_gcode_has(cmd, 'Y') ? (rel_xyz ? (y0 + mc_gcode_value(cmd, 'Y', 0.0f)) : mc_gcode_value(cmd, 'Y', y0)) : y0;
        const float zt = mc_gcode_has(cmd, 'Z') ? (rel_xyz ? (z0 + mc_gcode_value(cmd, 'Z', 0.0f)) : mc_gcode_value(cmd, 'Z', z0)) : z0;
        const float et = mc_gcode_has(cmd, 'E') ? (rel_e   ? (e0 + mc_gcode_value(cmd, 'E', 0.0f)) : mc_gcode_value(cmd, 'E', e0)) : e0;

        if (isnan(xt) || isnan(yt) || isnan(zt) || isnan(et) ||
            (fabsf(xt) > kModeMaxPositionMm) || (fabsf(yt) > kModeMaxPositionMm) ||
            (fabsf(zt) > kModeMaxPositionMm) || (fabsf(et) > kModeMaxPositionMm)) {
            mc_dbg_666_arc_status = 3U;
            return GcodeStatus::Error;
        }

        const bool has_i = mc_gcode_has(cmd, 'I');
        const bool has_j = mc_gcode_has(cmd, 'J');
        const bool has_r = mc_gcode_has(cmd, 'R');

        if (!has_i && !has_j && !has_r) {
            mc_reply_line("Error:Arc requires I/J or R");
            mc_dbg_666_arc_status = 3U;
            return GcodeStatus::Error;
        }

        const float dx = xt - x0;
        const float dy = yt - y0;
        const float dist_xy = hypotf(dx, dy);
        const bool is_full_circle = (dist_xy < 1e-4f);

        float cx = 0.0f;
        float cy = 0.0f;
        float radius = 0.0f;

        if (has_r) {
            if (is_full_circle) {
                mc_reply_line("Error:Arc full circle requires I/J");
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
            if (!mc_gcode_has_value(cmd, 'R')) {
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
            const float r_param = mc_gcode_value(cmd, 'R', 0.0f);
            radius = fabsf(r_param);
            if (radius < MC_ARC_MIN_RADIUS_MM) {
                mc_reply_line("Error:Arc radius too small");
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
            if (radius < (dist_xy * 0.5f - 1e-4f)) {
                mc_reply_line("Error:Arc radius too small for endpoints");
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }

            const float mx = (x0 + xt) * 0.5f;
            const float my = (y0 + yt) * 0.5f;
            const float h_sq = (radius * radius) - (0.25f * dist_xy * dist_xy);
            const float h = (h_sq > 0.0f) ? sqrtf(h_sq) : 0.0f;
            const float nx = -dy / dist_xy;
            const float ny = dx / dist_xy;

            float dir_sign = is_cw ? -1.0f : 1.0f;
            if (r_param < 0.0f) {
                dir_sign = -dir_sign;
            }
            cx = mx + (dir_sign * h * nx);
            cy = my + (dir_sign * h * ny);
        } else {
            const float offset_i = mc_gcode_value(cmd, 'I', 0.0f);
            const float offset_j = mc_gcode_value(cmd, 'J', 0.0f);
            cx = x0 + offset_i;
            cy = y0 + offset_j;
            radius = hypotf(offset_i, offset_j);
            if (radius < MC_ARC_MIN_RADIUS_MM) {
                mc_reply_line("Error:Arc radius too small");
                mc_dbg_666_arc_status = 3U;
                return GcodeStatus::Error;
            }
        }

        const float v_start_x = x0 - cx;
        const float v_start_y = y0 - cy;
        const float theta_start = atan2f(v_start_y, v_start_x);

        float d_theta = 0.0f;
        if (is_full_circle) {
            d_theta = is_cw ? (-2.0f * kPi) : (2.0f * kPi);
        } else {
            const float v_target_x = xt - cx;
            const float v_target_y = yt - cy;
            const float theta_target = atan2f(v_target_y, v_target_x);
            d_theta = theta_target - theta_start;
            if (is_cw) {
                if (d_theta >= 0.0f) { d_theta -= (2.0f * kPi); }
            } else {
                if (d_theta <= 0.0f) { d_theta += (2.0f * kPi); }
            }
        }

        const float arc_len = fabsf(d_theta) * radius;
        uint32_t n_seg = static_cast<uint32_t>(ceilf(arc_len / MC_ARC_SEGMENT_MM));
        if (n_seg < MC_ARC_MIN_SEGMENTS) { n_seg = MC_ARC_MIN_SEGMENTS; }
        if (n_seg > MC_ARC_MAX_SEGMENTS) { n_seg = MC_ARC_MAX_SEGMENTS; }

        const float d_angle = d_theta / static_cast<float>(n_seg);

        g_arc.active          = true;
        g_arc.seg_in_progress = false;
        g_arc.current_seg     = 1;
        g_arc.total_segs       = n_seg;
        g_arc.cx              = cx;
        g_arc.cy              = cy;
        g_arc.radius          = radius;
        g_arc.theta_start     = theta_start;
        g_arc.d_angle         = d_angle;
        g_arc.cos_a           = cosf(d_angle);
        g_arc.sin_a           = sinf(d_angle);
        g_arc.rx              = x0 - cx;
        g_arc.ry              = y0 - cy;
        g_arc.start_pos[0]    = x0; g_arc.start_pos[1] = y0; g_arc.start_pos[2] = z0; g_arc.start_pos[3] = e0;
        g_arc.target_pos[0]   = xt; g_arc.target_pos[1] = yt; g_arc.target_pos[2] = zt; g_arc.target_pos[3] = et;
        g_arc.f_val           = f_val;
        g_arc.has_f           = has_f;
        g_arc.saved_rel       = mc_mode_relative_get();

        mc_dbg_665_arc_seg_total = n_seg;
        mc_dbg_666_arc_status    = 1U;
    }

    if (!g_arc.active) {
        return GcodeStatus::Done;
    }

    while (g_arc.current_seg <= g_arc.total_segs) {
        if (mc_plan_count() >= (kPlanQueueSize - 1U)) {
            return GcodeStatus::Busy;
        }

        const uint32_t k = g_arc.current_seg;
        const bool is_last = (k == g_arc.total_segs);

        float xk, yk, zk, ek;
        if (is_last) {
            xk = g_arc.target_pos[0];
            yk = g_arc.target_pos[1];
            zk = g_arc.target_pos[2];
            ek = g_arc.target_pos[3];
        } else {
            const float frac = static_cast<float>(k) / static_cast<float>(g_arc.total_segs);
            zk = g_arc.start_pos[2] + ((g_arc.target_pos[2] - g_arc.start_pos[2]) * frac);
            ek = g_arc.start_pos[3] + ((g_arc.target_pos[3] - g_arc.start_pos[3]) * frac);

            if (!g_arc.seg_in_progress) {
                if ((k % MC_ARC_CORRECTION_N) == 0U) {
                    const float theta_k = g_arc.theta_start + (g_arc.d_angle * static_cast<float>(k));
                    g_arc.rx = g_arc.radius * cosf(theta_k);
                    g_arc.ry = g_arc.radius * sinf(theta_k);
                } else {
                    const float rx_new = (g_arc.rx * g_arc.cos_a) - (g_arc.ry * g_arc.sin_a);
                    const float ry_new = (g_arc.rx * g_arc.sin_a) + (g_arc.ry * g_arc.cos_a);
                    g_arc.rx = rx_new;
                    g_arc.ry = ry_new;
                }
            }
            xk = g_arc.cx + g_arc.rx;
            yk = g_arc.cy + g_arc.ry;
        }

        GcodeCommand cmd_seg = {};
        cmd_seg.letter = 'G';
        cmd_seg.number = 1;
        cmd_seg.sub    = -1;

        cmd_seg.params[0].letter    = 'X';
        cmd_seg.params[0].has_value = true;
        cmd_seg.params[0].value     = xk;

        cmd_seg.params[1].letter    = 'Y';
        cmd_seg.params[1].has_value = true;
        cmd_seg.params[1].value     = yk;

        uint8_t pc = 2U;
        if (g_arc.target_pos[2] != g_arc.start_pos[2]) {
            cmd_seg.params[pc].letter    = 'Z';
            cmd_seg.params[pc].has_value = true;
            cmd_seg.params[pc].value     = zk;
            ++pc;
        }
        if (g_arc.target_pos[3] != g_arc.start_pos[3]) {
            cmd_seg.params[pc].letter    = 'E';
            cmd_seg.params[pc].has_value = true;
            if (mc_mode_e_relative_get()) {
                const float prev_e_frac = static_cast<float>(k - 1U) / static_cast<float>(g_arc.total_segs);
                const float prev_e = g_arc.start_pos[3] + ((g_arc.target_pos[3] - g_arc.start_pos[3]) * prev_e_frac);
                cmd_seg.params[pc].value = ek - prev_e;
            } else {
                cmd_seg.params[pc].value = ek;
            }
            ++pc;
        }
        if (g_arc.has_f && (k == 1U)) {
            cmd_seg.params[pc].letter    = 'F';
            cmd_seg.params[pc].has_value = true;
            cmd_seg.params[pc].value     = g_arc.f_val;
            ++pc;
        }
        cmd_seg.param_count = pc;

        mc_mode_relative_set(false);
        const GcodeStatus st = mc_gmove_run(cmd_seg, !g_arc.seg_in_progress);
        mc_mode_relative_set(g_arc.saved_rel);

        if (st == GcodeStatus::Busy) {
            g_arc.seg_in_progress = true;
            return GcodeStatus::Busy;
        } else if (st == GcodeStatus::Error) {
            mc_arc_abort();
            mc_dbg_666_arc_status = 4U;
            return GcodeStatus::Error;
        } else {
            g_arc.seg_in_progress = false;
            g_arc.current_seg += 1U;
        }
    }

    clear_arc_state();
    mc_dbg_666_arc_status = 2U;
    return GcodeStatus::Done;
}

}  // namespace mc
