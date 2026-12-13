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
#include "error.h"
#include <cmath>

extern "C" {
extern volatile uint32_t mc_dbg_593_ml_state;
extern volatile uint32_t mc_dbg_594_ml_result;
extern volatile uint32_t mc_dbg_595_ml_idx;
extern volatile uint32_t mc_dbg_597_ml_pts_done;
extern volatile int32_t  mc_dbg_598_ml_zmin_um;
extern volatile int32_t  mc_dbg_599_ml_zmax_um;
extern volatile uint32_t mc_dbg_603_ml_refused;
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
    (void)cmd;

    if (first_call) {
        // ۱. بررسی شرط‌های اولیه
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

        // آزادسازی جبران قبلی Z قبل از حرکت‌های پراب
        mc_zcomp_release();

        const uint8_t nx = mc_mesh_nx_get();
        const uint8_t ny = mc_mesh_ny_get();
        g_total_points = nx * ny;

        const float off_x = mc_probe_offset_get(0U);
        const float off_y = mc_probe_offset_get(1U);

        const float p_xmin = MC_PROBE_SAFE_MIN_X_MM + MC_MESH_MARGIN_MM;
        const float p_xmax = MC_PROBE_SAFE_MAX_X_MM - MC_MESH_MARGIN_MM;
        const float p_ymin = MC_PROBE_SAFE_MIN_Y_MM + MC_MESH_MARGIN_MM;
        const float p_ymax = MC_PROBE_SAFE_MAX_Y_MM - MC_MESH_MARGIN_MM;

        const float dx = (nx > 1U) ? ((p_xmax - p_xmin) / static_cast<float>(nx - 1U)) : 0.0f;
        const float dy = (ny > 1U) ? ((p_ymax - p_ymin) / static_cast<float>(ny - 1U)) : 0.0f;

        // تولید مسیر S شکل و اعتبارسنجی تمام نقاط در ابتدا
        uint8_t count = 0U;
        for (uint8_t iy = 0U; iy < ny; iy++) {
            const bool reverse_row = ((iy % 2U) != 0U);
            for (uint8_t col = 0U; col < nx; col++) {
                const uint8_t ix = reverse_row ? ((nx - 1U) - col) : col;
                const float px = p_xmin + (static_cast<float>(ix) * dx);
                const float py = p_ymin + (static_cast<float>(iy) * dy);
                const float nx_pos = px - off_x;
                const float ny_pos = py - off_y;

                if (!mc_probe_point_ok(nx_pos, ny_pos)) {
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

        g_point_idx = 0U;
        mc_dbg_593_ml_state    = 1U;  // 1 = probing
        mc_dbg_594_ml_result   = 0U;
        mc_dbg_595_ml_idx      = 0U;
        mc_dbg_597_ml_pts_done = 0U;

        // آماده‌سازی دستور G30 برای هر نقطه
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
        if (mc_gcode_g30(g_g30_cmd, probe_first) == GcodeStatus::Busy) {
            probe_first = false;
            return GcodeStatus::Busy;
        }
        probe_first = true;

        // پس از اتمام G30، ارتفاع اندازه‌گیری‌شده را از موقعیت Z می‌خوانیم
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

        // بالا بردن Z به ارتفاع ایمن در پایان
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

    return GcodeStatus::Done;
}

}  // namespace mc
