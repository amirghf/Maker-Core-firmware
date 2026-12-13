// پیاده‌سازی ماژول تراز بستر مش (بند ۱۴.۳) + متغیرهای دیباگ ۵۹۳ تا ۶۰۳.
#include "bed_mesh.h"
#include "probe.h"
#include <cmath>
#include <algorithm>
#include <cstring>

extern "C" {
volatile uint32_t mc_dbg_593_ml_state    = 0;  // 0 بیکار، 1 در حال اندازه‌گیری، 2 تمام شد، 3 خطا
volatile uint32_t mc_dbg_594_ml_result   = 0;  // نتیجه آخرین G29
volatile uint32_t mc_dbg_595_ml_idx      = 0;  // شماره نقطه جاری G29
volatile uint32_t mc_dbg_596_ml_enabled  = 0;  // 1 = مش فعال
volatile uint32_t mc_dbg_597_ml_pts_done = 0;  // تعداد نقاط اندازه‌گیری‌شده
volatile int32_t  mc_dbg_598_ml_zmin_um  = 0;  // کمینه مقدار جدول (میکرومتر)
volatile int32_t  mc_dbg_599_ml_zmax_um  = 0;  // بیشینه مقدار جدول (میکرومتر)
volatile uint32_t mc_dbg_601_ml_fade_um  = 0;  // ارتفاع fade (میکرومتر)
volatile uint32_t mc_dbg_602_ml_seg_cnt  = 0;  // تعداد قطعه‌های ساخته‌شده
}

namespace mc {
namespace {

bool    g_mesh_valid   = false;
bool    g_mesh_enabled = false;
uint8_t g_mesh_nx      = MC_MESH_POINTS_X;
uint8_t g_mesh_ny      = MC_MESH_POINTS_Y;
float   g_mesh_fade_mm = 0.0f;

int32_t g_mesh_grid[kMeshMaxPointsY][kMeshMaxPointsX] = {};

void update_min_max_debug() {
    if (!g_mesh_valid) {
        mc_dbg_598_ml_zmin_um = 0;
        mc_dbg_599_ml_zmax_um = 0;
        return;
    }
    int32_t min_v = g_mesh_grid[0][0];
    int32_t max_v = g_mesh_grid[0][0];
    for (uint8_t iy = 0U; iy < g_mesh_ny; iy++) {
        for (uint8_t ix = 0U; ix < g_mesh_nx; ix++) {
            const int32_t v = g_mesh_grid[iy][ix];
            if (v < min_v) { min_v = v; }
            if (v > max_v) { max_v = v; }
        }
    }
    mc_dbg_598_ml_zmin_um = min_v;
    mc_dbg_599_ml_zmax_um = max_v;
}

}  // namespace

void mc_mesh_init() {
    g_mesh_valid   = false;
    g_mesh_enabled = false;
    g_mesh_nx      = MC_MESH_POINTS_X;
    g_mesh_ny      = MC_MESH_POINTS_Y;
    g_mesh_fade_mm = 0.0f;
    std::memset(g_mesh_grid, 0, sizeof(g_mesh_grid));

    mc_dbg_593_ml_state    = 0U;
    mc_dbg_594_ml_result   = 0U;
    mc_dbg_595_ml_idx      = 0U;
    mc_dbg_596_ml_enabled  = 0U;
    mc_dbg_597_ml_pts_done = 0U;
    mc_dbg_598_ml_zmin_um  = 0;
    mc_dbg_599_ml_zmax_um  = 0;
    mc_dbg_601_ml_fade_um  = 0U;
    mc_dbg_602_ml_seg_cnt  = 0U;
}

bool mc_mesh_valid_get() {
    return g_mesh_valid;
}

bool mc_mesh_enabled_get() {
    return g_mesh_enabled && g_mesh_valid;
}

void mc_mesh_enabled_set(bool enable) {
    if (enable && !g_mesh_valid) {
        return;
    }
    g_mesh_enabled = enable;
    mc_dbg_596_ml_enabled = (g_mesh_enabled && g_mesh_valid) ? 1U : 0U;
}

float mc_mesh_fade_get() {
    return g_mesh_fade_mm;
}

bool mc_mesh_fade_set(float fade_mm) {
    if (std::isnan(fade_mm) || (fade_mm < 0.0f) || (fade_mm > 100.0f)) {
        return false;
    }
    g_mesh_fade_mm = fade_mm;
    mc_dbg_601_ml_fade_um = static_cast<uint32_t>(lroundf(fade_mm * 1000.0f));
    return true;
}

uint8_t mc_mesh_nx_get() {
    return g_mesh_nx;
}

uint8_t mc_mesh_ny_get() {
    return g_mesh_ny;
}

int32_t mc_mesh_point_get_um(uint8_t ix, uint8_t iy) {
    if ((ix >= kMeshMaxPointsX) || (iy >= kMeshMaxPointsY)) {
        return 0;
    }
    return g_mesh_grid[iy][ix];
}

void mc_mesh_point_set_um(uint8_t ix, uint8_t iy, int32_t corr_um) {
    if ((ix >= kMeshMaxPointsX) || (iy >= kMeshMaxPointsY)) {
        return;
    }
    g_mesh_grid[iy][ix] = corr_um;
}

void mc_mesh_grid_clear() {
    g_mesh_valid   = false;
    g_mesh_enabled = false;
    std::memset(g_mesh_grid, 0, sizeof(g_mesh_grid));
    mc_dbg_596_ml_enabled = 0U;
    update_min_max_debug();
}

void mc_mesh_grid_commit_valid() {
    g_mesh_valid = true;
    update_min_max_debug();
}

float mc_mesh_interpolate(float x_nozzle, float y_nozzle) {
    if (!g_mesh_valid) {
        return 0.0f;
    }

    const float off_x = mc_probe_offset_get(0U);
    const float off_y = mc_probe_offset_get(1U);

    const float p_xmin = MC_PROBE_SAFE_MIN_X_MM + MC_MESH_MARGIN_MM;
    const float p_xmax = MC_PROBE_SAFE_MAX_X_MM - MC_MESH_MARGIN_MM;
    const float p_ymin = MC_PROBE_SAFE_MIN_Y_MM + MC_MESH_MARGIN_MM;
    const float p_ymax = MC_PROBE_SAFE_MAX_Y_MM - MC_MESH_MARGIN_MM;

    const float n_xmin = p_xmin - off_x;
    const float n_xmax = p_xmax - off_x;
    const float n_ymin = p_ymin - off_y;
    const float n_ymax = p_ymax - off_y;

    const float x = std::max(n_xmin, std::min(x_nozzle, n_xmax));
    const float y = std::max(n_ymin, std::min(y_nozzle, n_ymax));

    const float dx = (g_mesh_nx > 1U) ? ((n_xmax - n_xmin) / static_cast<float>(g_mesh_nx - 1U)) : 1.0f;
    const float dy = (g_mesh_ny > 1U) ? ((n_ymax - n_ymin) / static_cast<float>(g_mesh_ny - 1U)) : 1.0f;

    float fx = (x - n_xmin) / dx;
    float fy = (y - n_ymin) / dy;

    uint8_t ix = static_cast<uint8_t>(fx);
    uint8_t iy = static_cast<uint8_t>(fy);

    if (ix >= (g_mesh_nx - 1U)) { ix = g_mesh_nx - 2U; }
    if (iy >= (g_mesh_ny - 1U)) { iy = g_mesh_ny - 2U; }

    const float tx = fx - static_cast<float>(ix);
    const float ty = fy - static_cast<float>(iy);

    const float z00 = static_cast<float>(g_mesh_grid[iy][ix]);
    const float z10 = static_cast<float>(g_mesh_grid[iy][ix + 1U]);
    const float z01 = static_cast<float>(g_mesh_grid[iy + 1U][ix]);
    const float z11 = static_cast<float>(g_mesh_grid[iy + 1U][ix + 1U]);

    const float z0 = z00 + tx * (z10 - z00);
    const float z1 = z01 + tx * (z11 - z01);

    const float corr_um = z0 + ty * (z1 - z0);
    return corr_um / 1000.0f;
}

void mc_mesh_poll() {
    mc_dbg_596_ml_enabled = (g_mesh_enabled && g_mesh_valid) ? 1U : 0U;
    mc_dbg_601_ml_fade_um = static_cast<uint32_t>(lroundf(g_mesh_fade_mm * 1000.0f));
    update_min_max_debug();
}

}  // namespace mc
