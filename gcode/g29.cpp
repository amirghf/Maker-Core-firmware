// G29: Auto bed leveling (mesh grid with BLTouch) - step 14.3.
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
#include "alert.h"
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
volatile uint32_t mc_dbg_618_ml_dry_cnt     = 0;
volatile uint32_t mc_dbg_623_ml_cap_um      = 0;
volatile uint32_t mc_dbg_624_ml_move_status = 0;
volatile int32_t  mc_dbg_625_ml_tgt_x_um    = 0;
volatile int32_t  mc_dbg_626_ml_tgt_y_um    = 0;
volatile int32_t  mc_dbg_627_ml_pos_x_um    = 0;
volatile int32_t  mc_dbg_628_ml_pos_y_um    = 0;
volatile int32_t  mc_dbg_629_ml_bed_z_um    = 0;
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

struct InternalMove {
    GcodeCommand cmd;
    bool first_call;
    bool active;
};

InternalMove g_internal_move = {};

void prepare_g0_move(float x, float y, float z, float feed_mm_min) {
    g_internal_move.cmd = {};
    g_internal_move.cmd.letter = 'G';
    g_internal_move.cmd.number = 0U;
    g_internal_move.cmd.sub = -1;
    g_internal_move.cmd.params[0] = { 'X', true, x };
    g_internal_move.cmd.params[1] = { 'Y', true, y };
    g_internal_move.cmd.params[2] = { 'Z', true, z };
    g_internal_move.cmd.params[3] = { 'F', true, feed_mm_min };
    g_internal_move.cmd.param_count = 4U;
    g_internal_move.first_call = true;
    g_internal_move.active = true;
    mc_dbg_624_ml_move_status = 1U;  // 1 = running
}

GcodeStatus drive_g0_move() {
    if (!g_internal_move.active) {
        return GcodeStatus::Done;
    }
    GcodeStatus s = mc_gmove_run(g_internal_move.cmd, g_internal_move.first_call);
    g_internal_move.first_call = false;

    if (s == GcodeStatus::Busy) {
        return GcodeStatus::Busy;
    }

    if (s == GcodeStatus::Error) {
        g_internal_move.active = false;
        mc_dbg_624_ml_move_status = 2U;  // 2 = error
        return GcodeStatus::Error;
    }

    // s == GcodeStatus::Done: wait for physical motion in queue to complete
    if (mc_mq_busy()) {
        return GcodeStatus::Busy;
    }

    g_internal_move.active = false;
    mc_dbg_624_ml_move_status = 0U;  // 0 = finished / idle
    return GcodeStatus::Done;
}

GcodeStatus fail_g29(uint32_t res_code, const char* msg) {
    mc_dbg_593_ml_state = 3U;  // 3 = error
    mc_dbg_594_ml_result = res_code;
    mc_dbg_603_ml_refused++;
    mc_probe_cap_set_mm(0.0f);
    mc_mesh_grid_clear();
    g_state = G29State::Idle;
    g_internal_move.active = false;
    mc_dbg_624_ml_move_status = 0U;
    mc_reply_error(msg);
    return GcodeStatus::Error;
}

GcodeStatus fail_g29_point(uint32_t res_code, const char* prefix, uint8_t pt_1based) {
    char buf[64];
    uint16_t n = mc_fmt_text(buf, sizeof(buf), 0U, prefix);
    n = mc_fmt_uint(buf, sizeof(buf), n, pt_1based);
    return fail_g29(res_code, buf);
}

}  // namespace

GcodeStatus mc_gcode_g29(const GcodeCommand& cmd, bool first_call) {
    if (first_call) {
        uint8_t bad_idx = 255U;
        float bad_x = 0.0f, bad_y = 0.0f;
        if (!mc_mesh_grid_fits_area(&bad_idx, &bad_x, &bad_y)) {
            mc_alert_raise(AlertLevel::Warning, "PROBE POINT OUTSIDE SAFE AREA", "CHECK MESH GRID POSITION");
            return fail_g29(10U, "G29: Mesh point outside workspace");
        }

        // 1. Check parameter D (dry run mode)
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
                return fail_g29(7U, "G29: Invalid D parameter");
            }

            if (is_dry_run) {
                mc_dbg_618_ml_dry_cnt++;

                float px_min = 0.0f, px_max = 0.0f, py_min = 0.0f, py_max = 0.0f;
                if (!mc_mesh_area_get(px_min, px_max, py_min, py_max)) {
                    return fail_g29(4U, "G29: Mesh area invalid");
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

        // 2. Check initial conditions for normal G29
        if (mc_is_killed()) {
            return fail_g29(3U, "G29: Machine killed");
        }

        if ((mc_homing_homed_mask() & 7U) != 7U) {
            return fail_g29(2U, "G29: Axes not homed");
        }

        if (mc_print_active() || mc_mq_busy() || mc_probe_busy()) {
            return fail_g29(6U, "G29: Machine busy");
        }

        float px_min = 0.0f, px_max = 0.0f, py_min = 0.0f, py_max = 0.0f;
        if (!mc_mesh_area_get(px_min, px_max, py_min, py_max)) {
            return fail_g29(4U, "G29: Mesh area invalid");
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

        // Generate S-pattern path and validate all points before any move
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
                    mc_probe_note_unsafe_refused(px, py);
                    return fail_g29(4U, "G29: Unsafe probe point");
                }

                g_pts_nx[count] = nx_pos;
                g_pts_ny[count] = ny_pos;
                g_pts_ix[count] = ix;
                g_pts_iy[count] = iy;
                count++;
            }
        }

        // Release previous Z compensation before starting
        mc_zcomp_release();

        g_point_idx = 0U;
        mc_dbg_593_ml_state    = 1U;  // 1 = probing
        mc_dbg_594_ml_result   = 0U;
        mc_dbg_595_ml_idx      = 0U;
        mc_dbg_597_ml_pts_done = 0U;

        g_internal_move.active = false;
        mc_dbg_624_ml_move_status = 0U;

        g_g30_cmd = {};
        g_g30_cmd.letter = 'G';
        g_g30_cmd.number = 30U;
        g_g30_cmd.sub = -1;

        g_state = G29State::MoveClearance;
    }

    if (g_state == G29State::MoveClearance) {
        if (!g_internal_move.active) {
            const float cur_z = mc_position_get(2U);
            if (cur_z < MC_MESH_Z_CLEARANCE_MM) {
                prepare_g0_move(mc_position_get(0U), mc_position_get(1U), MC_MESH_Z_CLEARANCE_MM, 3000.0f);
            } else {
                g_state = G29State::MoveXY;
                return GcodeStatus::Busy;
            }
        }

        GcodeStatus s = drive_g0_move();
        if (s == GcodeStatus::Busy) { return GcodeStatus::Busy; }
        if (s == GcodeStatus::Error) {
            return fail_g29_point(9U, "G29: clearance move failed at point ", g_point_idx + 1U);
        }

        g_state = G29State::MoveXY;
        return GcodeStatus::Busy;
    }

    if (g_state == G29State::MoveXY) {
        if (g_point_idx >= g_total_points) {
            g_state = G29State::Finish;
            return GcodeStatus::Busy;
        }

        if (!g_internal_move.active) {
            mc_dbg_595_ml_idx = g_point_idx;
            const float target_x = g_pts_nx[g_point_idx];
            const float target_y = g_pts_ny[g_point_idx];
            const float cur_z = mc_position_get(2U);
            prepare_g0_move(target_x, target_y, cur_z, 3000.0f);
        }

        GcodeStatus s = drive_g0_move();
        if (s == GcodeStatus::Busy) { return GcodeStatus::Busy; }
        if (s == GcodeStatus::Error) {
            return fail_g29_point(9U, "G29: move failed at point ", g_point_idx + 1U);
        }

        // Physical move completed; check position tolerance before G30
        const float tgt_x = g_pts_nx[g_point_idx];
        const float tgt_y = g_pts_ny[g_point_idx];
        const float pos_x = mc_position_get(0U);
        const float pos_y = mc_position_get(1U);

        mc_dbg_625_ml_tgt_x_um = static_cast<int32_t>(lroundf(tgt_x * 1000.0f));
        mc_dbg_626_ml_tgt_y_um = static_cast<int32_t>(lroundf(tgt_y * 1000.0f));
        mc_dbg_627_ml_pos_x_um = static_cast<int32_t>(lroundf(pos_x * 1000.0f));
        mc_dbg_628_ml_pos_y_um = static_cast<int32_t>(lroundf(pos_y * 1000.0f));

        if ((std::abs(pos_x - tgt_x) >= 0.05f) || (std::abs(pos_y - tgt_y) >= 0.05f)) {
            return fail_g29_point(9U, "G29: position mismatch at point ", g_point_idx + 1U);
        }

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
                probe_first = true;
                return fail_g29(8U, "G29: Z too low to probe");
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
            return fail_g29_point(5U, "G29: probe failed at point ", g_point_idx + 1U);
        }

        float z_bed_mm = 0.0f;
        if (!mc_probe_last_bed_z_get(z_bed_mm)) {
            return fail_g29_point(5U, "G29: probe failed at point ", g_point_idx + 1U);
        }

        // Record bed height in mesh: positive z_bed_mm means bed is higher and nozzle must raise.
        // Positive zcomp direction matches positive z_bed_mm (zcomp adds positive value to motor Z to raise nozzle).
        const int32_t corr_um = static_cast<int32_t>(lroundf(z_bed_mm * 1000.0f));
        mc_dbg_629_ml_bed_z_um = corr_um;

        const uint8_t ix = g_pts_ix[g_point_idx];
        const uint8_t iy = g_pts_iy[g_point_idx];
        mc_mesh_point_set_um(ix, iy, corr_um);

        g_point_idx++;
        mc_dbg_597_ml_pts_done = g_point_idx;

        g_state = G29State::MoveClearance;
        return GcodeStatus::Busy;
    }

    if (g_state == G29State::Finish) {
        if (!g_internal_move.active) {
            mc_probe_cap_set_mm(0.0f);
            prepare_g0_move(mc_position_get(0U), mc_position_get(1U), MC_MESH_Z_CLEARANCE_MM, 3000.0f);
        }

        GcodeStatus s = drive_g0_move();
        if (s == GcodeStatus::Busy) { return GcodeStatus::Busy; }
        if (s == GcodeStatus::Error) {
            return fail_g29(9U, "G29: finish move failed");
        }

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
