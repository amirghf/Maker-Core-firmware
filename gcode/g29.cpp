// G29: تراز خودکار بستر (شبکه مش با BLTouch) - بند ۱۴.۳.
#include "gcode_handlers.h"
#include "bed_mesh.h"
#include "zcomp.h"
#include "probe.h"
#include "homing.h"
#include "motion_queue.h"
#include "motion_cmd.h"
#include "machine_state.h"
#include "print_state.h"
#include "host_reply.h"
#include "text_format.h"
#include "soft_limits.h"
#include "error.h"
#include <cmath>
#include <algorithm>

extern "C" {
extern volatile uint32_t mc_dbg_593_ml_state;
extern volatile uint32_t mc_dbg_594_ml_result;
extern volatile uint32_t mc_dbg_595_ml_idx;
extern volatile uint32_t mc_dbg_597_ml_pts_done;
extern volatile int32_t  mc_dbg_598_ml_zmin_um;
extern volatile int32_t  mc_dbg_599_ml_zmax_um;
extern volatile uint32_t mc_dbg_603_ml_refused;
volatile uint32_t mc_dbg_618_ml_dry_cnt = 0;
volatile uint32_t mc_dbg_623_ml_cap_um  = 0;
}

namespace mc {
namespace {

enum class G29State : uint8_t {
    Idle = 0,
    MoveClearance,
    MoveXY,
    ProbePoint,
    Finish
};

G29State g_state = G29State::Idle;
uint8_t  g_point_idx = 0;
uint8_t  g_total_points = 0;
GcodeCommand g_g30_cmd = {};
float    g_pts_nx[25];
float    g_pts_ny[25];
uint8_t  g_pts_ix[25];
uint8_t  g_pts_iy[25];

GcodeStatus enqueue_g0_move(float x, float y, float z, float feed_mm_min) {
    GcodeCommand c = {};
    c.letter = 'G';
    c.number = 0U;
    c.sub = -1;
    c.params[0] = { 'X', true, x };
    c.params[1] = { 'Y', true, y };
    c.params[2] = { 'Z', true, z };
    c.params[3] = { 'F', true, feed_mm_min };
    c.param_count = 4U;
    return mc_gmove_run(c, true);
}

}  // namespace

GcodeStatus mc_gcode_g29(const GcodeCommand& cmd, bool first_call) {
    if (first_call) {
        // ۱. بررسی پارامتر D (حالت خشک)
        if (mc_gcode_has(cmd, 'D')) {
            bool d_valid = false;
            bool is_dry_run = false;

            if (mc_gcode_has_value(cmd, 'D')) {
                const float d_val = mc_gcode_value(cmd, 'D', -1.0f);
                if (std::abs(d_val - 1.0f) < 0.001f) {
                    d_valid = true;
                    is_dry_run = true;
                } else if (std::abs(d_val - 0.0f) < 0.001f) {
                    d_valid = true;
                    is_dry_run = false;
                }
            }

            if (!d_valid) {
                mc_dbg_593_ml_state  = 3U;
                mc_dbg_594_ml_result = 7U;
                mc_dbg_603_ml_refused++;
                mc_reply_error("G29: Invalid D parameter");
                return GcodeStatus::Error;
            }

            if (is_dry_run) {
                mc_dbg_618_ml_dry_cnt++;

                float px_min = 0.0f, px_max = 0.0f, py_min = 0.0f, py_max = 0.0f;
                if (!mc_mesh_area_get(px_min, px_max, py_min, py_max)) {
                    mc_dbg_593_ml_state  = 3U;
                    mc_dbg_594_ml_result = 4U;
                    mc_dbg_603_ml_refused++;
                    mc_reply_error("G29: Mesh area invalid");
                    return GcodeStatus::Error;
                }

                const uint8_t nx = mc_mesh_nx_get();
                const uint8_t ny = mc_mesh_ny_get();
                const uint16_t total = static_cast<uint16_t>(nx) * static_cast<uint16_t>(ny);
                const float off_x = mc_probe_offset_get(0U);
                const float off_y = mc_probe_offset_get(1U);

                const float dx = (nx > 1U) ? ((px_max - px_min) / static_cast<float>(nx - 1U)) : 0.0f;
                const float dy = (ny > 1U) ? ((py_max - py_min) / static_cast<float>(ny - 1U)) : 0.0f;

                char buf[128];
                const uint16_t cap = static_cast<uint16_t>(sizeof(buf));

                uint16_t n = mc_fmt_text(buf, cap, 0U, "G29 dry run: area X:");
                n = mc_fmt_float(buf, cap, n, px_min, 2U);
                n = mc_fmt_text(buf, cap, n, "..");
                n = mc_fmt_float(buf, cap, n, px_max, 2U);
                n = mc_fmt_text(buf, cap, n, " Y:");
                n = mc_fmt_float(buf, cap, n, py_min, 2U);
                n = mc_fmt_text(buf, cap, n, "..");
                n = mc_fmt_float(buf, cap, n, py_max, 2U);
                mc_reply_line(buf);

                n = mc_fmt_text(buf, cap, 0U, "G29 dry run: points ");
                n = mc_fmt_uint(buf, cap, n, nx);
                n = mc_fmt_text(buf, cap, n, "x");
                n = mc_fmt_uint(buf, cap, n, ny);
                mc_reply_line(buf);

                uint16_t pt_num = 1U;
                for (uint8_t iy = 0U; iy < ny; iy++) {
                    const bool reverse_row = ((iy % 2U) != 0U);
                    for (uint8_t col = 0U; col < nx; col++) {
                        const uint8_t ix = reverse_row ? ((nx - 1U) - col) : col;
                        const float px = px_min + (static_cast<float>(ix) * dx);
                        const float py = py_min + (static_cast<float>(iy) * dy);
                        const float nx_pos = px - off_x;
                        const float ny_pos = py - off_y;

                        n = mc_fmt_text(buf, cap, 0U, "P");
                        n = mc_fmt_uint(buf, cap, n, pt_num);
                        n = mc_fmt_text(buf, cap, n, "/");
                        n = mc_fmt_uint(buf, cap, n, total);
                        n = mc_fmt_text(buf, cap, n, " Probe X:");
                        n = mc_fmt_float(buf, cap, n, px, 2U);
                        n = mc_fmt_text(buf, cap, n, " Y:");
                        n = mc_fmt_float(buf, cap, n, py, 2U);
                        n = mc_fmt_text(buf, cap, n, " Nozzle X:");
                        n = mc_fmt_float(buf, cap, n, nx_pos, 2U);
                        n = mc_fmt_text(buf, cap, n, " Y:");
                        n = mc_fmt_float(buf, cap, n, ny_pos, 2U);
                        mc_reply_line(buf);

                        pt_num++;
                    }
                }
                return GcodeStatus::Done;
            }
        }

        // ۲. بررسی شرط‌های اولیه G29 عادی
        if (mc_is_killed()) {
            mc_dbg_593_ml_state  = 3U;
            mc_dbg_594_ml_result = 3U;
            mc_dbg_603_ml_refused++;
            return GcodeStatus::Error;
        }

        if ((mc_homing_homed_mask() & 7U) != 7U) {
            mc_dbg_593_ml_state  = 3U;
            mc_dbg_594_ml_result = 2U;
            mc_dbg_603_ml_refused++;
            mc_reply_error("G29: Axes not homed");
            return GcodeStatus::Error;
        }

        if (mc_print_active() || mc_mq_busy() || mc_probe_busy()) {
            mc_dbg_593_ml_state  = 3U;
            mc_dbg_594_ml_result = 6U;
            mc_dbg_603_ml_refused++;
            mc_reply_error("G29: Machine busy");
            return GcodeStatus::Error;
        }

        float px_min = 0.0f, px_max = 0.0f, py_min = 0.0f, py_max = 0.0f;
        if (!mc_mesh_area_get(px_min, px_max, py_min, py_max)) {
            mc_dbg_593_ml_state  = 3U;
            mc_dbg_594_ml_result = 4U;
            mc_dbg_603_ml_refused++;
            mc_reply_error("G29: Mesh area invalid");
            return GcodeStatus::Error;
        }

        const uint8_t nx = mc_mesh_nx_get();
        const uint8_t ny = mc_mesh_ny_get();
        g_total_points = nx * ny;

        const float off_x = mc_probe_offset_get(0U);
        const float off_y = mc_probe_offset_get(1U);

        const float dx = (nx > 1U) ? ((px_max - px_min) / static_cast<float>(nx - 1U)) : 0.0f;
        const float dy = (ny > 1U) ? ((py_max - py_min) / static_cast<float>(ny - 1U)) : 0.0f;

        const float soft_min_x = mc_softlimit_min_get(0U);
        const float soft_max_x = mc_softlimit_max_get(0U);
        const float soft_min_y = mc_softlimit_min_get(1U);
        const float soft_max_y = mc_softlimit_max_get(1U);

        // تولید مسیر S شکل و اعتبارسنجی تمام نقاط قبل از هر حرکت
        uint8_t count = 0U;
        for (uint8_t iy = 0U; iy < ny; iy++) {
            const bool reverse_row = ((iy % 2U) != 0U);
            for (uint8_t col = 0U; col < nx; col++) {
                const uint8_t ix = reverse_row ? ((nx - 1U) - col) : col;
                const float px = px_min + (static_cast<float>(ix) * dx);
                const float py = py_min + (static_cast<float>(iy) * dy);
                const float nx_pos = px - off_x;
                const float ny_pos = py - off_y;

                const bool sensor_ok = mc_probe_point_ok(nx_pos, ny_pos);
                const bool nozzle_x_ok = (nx_pos >= (soft_min_x + MC_MESH_NOZZLE_EDGE_MM)) &&
                                         (nx_pos <= (soft_max_x - MC_MESH_NOZZLE_EDGE_MM));
                const bool nozzle_y_ok = (ny_pos >= (soft_min_y + MC_MESH_NOZZLE_EDGE_MM)) &&
                                         (ny_pos <= (soft_max_y - MC_MESH_NOZZLE_EDGE_MM));

                if (!sensor_ok || !nozzle_x_ok || !nozzle_y_ok) {
                    mc_dbg_593_ml_state  = 3U;
                    mc_dbg_594_ml_result = 4U;
                    mc_dbg_603_ml_refused++;
                    mc_probe_note_unsafe_refused(px, py);
                    mc_reply_error("G29: Unsafe probe point");
                    return GcodeStatus::Error;
                }

                g_pts_nx[count] = nx_pos;
                g_pts_ny[count] = ny_pos;
                g_pts_ix[count] = ix;
                g_pts_iy[count] = iy;
                count++;
            }
        }

        // آزادسازی جبران قبلی Z قبل از شروع
        mc_zcomp_release();

        g_point_idx = 0U;
        mc_dbg_593_ml_state    = 1U;  // 1 = probing
        mc_dbg_594_ml_result   = 0U;
        mc_dbg_595_ml_idx      = 0U;
        mc_dbg_597_ml_pts_done = 0U;

        g_g30_cmd = {};
        g_g30_cmd.letter = 'G';
        g_g30_cmd.number = 30U;
        g_g30_cmd.sub = -1;

        g_state = G29State::MoveClearance;
    }

    if (g_state == G29State::MoveClearance) {
        if (mc_mq_busy()) { return GcodeStatus::Busy; }

        const float cur_z = mc_position_get(2U);
        if (cur_z < MC_MESH_Z_CLEARANCE_MM) {
            (void)enqueue_g0_move(mc_position_get(0U), mc_position_get(1U), MC_MESH_Z_CLEARANCE_MM, 3000.0f);
        }
        g_state = G29State::MoveXY;
        return GcodeStatus::Busy;
    }

    if (g_state == G29State::MoveXY) {
        if (mc_mq_busy()) { return GcodeStatus::Busy; }

        if (g_point_idx >= g_total_points) {
            g_state = G29State::Finish;
            return GcodeStatus::Busy;
        }

        mc_dbg_595_ml_idx = g_point_idx;
        const float target_x = g_pts_nx[g_point_idx];
        const float target_y = g_pts_ny[g_point_idx];
        const float cur_z = mc_position_get(2U);

        (void)enqueue_g0_move(target_x, target_y, cur_z, 3000.0f);
        g_state = G29State::ProbePoint;
        return GcodeStatus::Busy;
    }

    if (g_state == G29State::ProbePoint) {
        if (mc_mq_busy()) { return GcodeStatus::Busy; }

        static bool probe_first = true;
        if (probe_first) {
            const float cur_z = mc_position_get(2U);
            const float cap = cur_z - MC_MESH_PROBE_MIN_Z_MM;
            if (cap < 0.5f) {
                mc_probe_cap_set_mm(0.0f);
                mc_dbg_593_ml_state  = 3U;
                mc_dbg_594_ml_result = 8U;
                mc_dbg_603_ml_refused++;
                mc_mesh_grid_clear();
                g_state = G29State::Idle;
                probe_first = true;
                mc_reply_error("G29: Z too low to probe");
                return GcodeStatus::Error;
            }
            mc_probe_cap_set_mm(cap);
            mc_dbg_623_ml_cap_um = static_cast<uint32_t>(lroundf(cap * 1000.0f));
        }

        GcodeStatus status = mc_gcode_g30(g_g30_cmd, probe_first);
        if (status == GcodeStatus::Busy) {
            probe_first = false;
            return GcodeStatus::Busy;
        }

        probe_first = true;
        mc_probe_cap_set_mm(0.0f);

        if (status == GcodeStatus::Error) {
            mc_dbg_593_ml_state  = 3U;
            mc_dbg_594_ml_result = 5U;
            mc_dbg_603_ml_refused++;
            mc_mesh_grid_clear();
            g_state = G29State::Idle;

            char buf[64];
            uint16_t n = mc_fmt_text(buf, sizeof(buf), 0U, "G29: probe failed at point ");
            n = mc_fmt_uint(buf, sizeof(buf), n, g_point_idx + 1U);
            mc_reply_error(buf);
            return GcodeStatus::Error;
        }

        const float z_meas = mc_position_get(2U);
        const float z_ref  = -mc_probe_offset_get(2U);  // مثبت (مثلاً 1.95)
        const float corr_mm = z_meas - z_ref;
        const int32_t corr_um = lroundf(corr_mm * 1000.0f);

        const uint8_t ix = g_pts_ix[g_point_idx];
        const uint8_t iy = g_pts_iy[g_point_idx];
        mc_mesh_point_set_um(ix, iy, corr_um);

        g_point_idx++;
        mc_dbg_597_ml_pts_done = g_point_idx;

        g_state = G29State::MoveClearance;
        return GcodeStatus::Busy;
    }

    if (g_state == G29State::Finish) {
        if (mc_mq_busy()) { return GcodeStatus::Busy; }

        mc_probe_cap_set_mm(0.0f);

        (void)enqueue_g0_move(mc_position_get(0U), mc_position_get(1U), MC_MESH_Z_CLEARANCE_MM, 3000.0f);

        mc_mesh_grid_commit_valid();
        mc_mesh_enabled_set(true);

        mc_dbg_593_ml_state  = 2U;  // 2 = finished
        mc_dbg_594_ml_result = 1U;  // 1 = success

        g_state = G29State::Idle;

        char buf[96];
        uint16_t n = 0U;
        const uint16_t cap = static_cast<uint16_t>(sizeof(buf));
        n = mc_fmt_text(buf, cap, n, "Mesh Bed Leveling Done. Min:");
        n = mc_fmt_float(buf, cap, n, static_cast<float>(mc_dbg_598_ml_zmin_um) / 1000.0f, 3U);
        n = mc_fmt_text(buf, cap, n, " Max:");
        n = mc_fmt_float(buf, cap, n, static_cast<float>(mc_dbg_599_ml_zmax_um) / 1000.0f, 3U);
        mc_reply_line(buf);

        return GcodeStatus::Done;
    }

    mc_probe_cap_set_mm(0.0f);
    return GcodeStatus::Done;
}

}  // namespace mc
