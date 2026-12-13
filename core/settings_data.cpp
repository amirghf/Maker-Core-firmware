// جمع‌آوری، بررسی و اعمال تنظیمات فرمویر (بند ۷.۳ + ۳-ج سازگاری EEPROM) + متغیرهای دیباگ ۲۸۲ تا ۲۸۷.
#include "settings_data.h"
#include "motion_modes.h"
#include "motion_limits.h"
#include "planner.h"
#include "soft_limits.h"
#include "probe.h"
#include "extruder.h"
#include "heater_ex.h"
#include "linear_advance.h"
#include "scurve.h"
#include "bed_mesh.h"
#include "input_shaper.h"
#include "../config/mc_config.h"
#include <cmath>
#include <cstring>

// ---------------- متغیرهای debug (Live Expressions در CubeIDE) ----------------
extern "C" {
volatile uint32_t mc_dbg_282_cfg_last_cmd   = 0;  // خواندنی: شماره آخرین دستور اجراشده
volatile uint32_t mc_dbg_283_cfg_result     = 0;  // خواندنی: نتیجه آخرین دستور
volatile uint32_t mc_dbg_284_cfg_save_cnt   = 0;  // خواندنی: تعداد M500 موفق
volatile uint32_t mc_dbg_285_cfg_load_cnt   = 0;  // خواندنی: تعداد M501 موفق
volatile uint32_t mc_dbg_286_cfg_len        = 0;  // خواندنی: طول payload آخرین M500 یا M501
volatile uint32_t mc_dbg_287_cfg_store_res = 0;  // خواندنی: آخرین مقدار mc_settings_result() دیده‌شده
}

namespace mc {
namespace {

constexpr uint16_t kPayloadVersionV1 = 1U;
constexpr uint16_t kPayloadVersionV2 = MC_CFG_PAYLOAD_VERSION;  // 2

constexpr uint16_t kPayloadLenV1 = 86U;
constexpr uint16_t kPayloadLenV2 = 208U;

static_assert(kPayloadLenV2 <= kSettingsPayloadMax, "طول payload از حداکثر ظرفیت اسلات بیشتر است");

void put16(uint8_t* p, uint16_t v) { p[0] = static_cast<uint8_t>(v & 0xFFU); p[1] = static_cast<uint8_t>(v >> 8U); }
void put32(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFFU);
    p[1] = static_cast<uint8_t>((v >> 8U) & 0xFFU);
    p[2] = static_cast<uint8_t>((v >> 16U) & 0xFFU);
    p[3] = static_cast<uint8_t>((v >> 24U) & 0xFFU);
}
uint16_t get16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8U)); }
uint32_t get32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8U) |
           (static_cast<uint32_t>(p[2]) << 16U) | (static_cast<uint32_t>(p[3]) << 24U);
}

void put_float(uint8_t* p, float v) {
    static_assert(sizeof(float) == 4, "float باید 4 بایت باشد");
    uint32_t u = 0U;
    std::memcpy(&u, &v, sizeof(u));
    put32(p, u);
}

float get_float(const uint8_t* p) {
    static_assert(sizeof(float) == 4, "float باید 4 بایت باشد");
    uint32_t u = get32(p);
    float v = 0.0f;
    std::memcpy(&v, &u, sizeof(v));
    return v;
}

}  // namespace

void mc_cfg_note(uint32_t cmd, uint8_t result, uint16_t len, uint8_t store_res) {
    mc_dbg_282_cfg_last_cmd   = cmd;
    mc_dbg_283_cfg_result     = static_cast<uint32_t>(result);
    mc_dbg_286_cfg_len        = static_cast<uint32_t>(len);
    mc_dbg_287_cfg_store_res = static_cast<uint32_t>(store_res);
    if (result == 1U) {
        if (cmd == 500U) { mc_dbg_284_cfg_save_cnt = mc_dbg_284_cfg_save_cnt + 1U; }
        if (cmd == 501U) { mc_dbg_285_cfg_load_cnt = mc_dbg_285_cfg_load_cnt + 1U; }
    }
}

uint16_t mc_cfg_collect(uint8_t* out, uint16_t max_len) {
    if ((out == nullptr) || (max_len < kPayloadLenV2)) { return 0U; }

    std::memset(out, 0, kPayloadLenV2);

    put16(&out[0], kPayloadVersionV2);
    put16(&out[2], kPayloadLenV2);

    // ۱. گام بر میلی‌متر (M92)
    for (uint8_t i = 0U; i < 4U; i++) { put_float(&out[4U + (i * 4U)], mc_mode_spmm_get(i)); }

    // ۲. حداکثر سرعت (M203)
    for (uint8_t i = 0U; i < 4U; i++) { put_float(&out[20U + (i * 4U)], mc_mlim_feed_get(i)); }

    // ۳. شتاب (M204)
    for (uint8_t i = 0U; i < 3U; i++) { put_float(&out[36U + (i * 4U)], mc_mlim_acc_get(i)); }

    // ۴. حداقل سرعت (M205 S)
    put_float(&out[48U], mc_mlim_minfeed_get());

    // ۵. انحراف اتصال (M205 J)
    put32(&out[52U], mc_plan_jd_get());

    // ۶. حدود نرم‌افزاری (M211 S)
    out[56U] = mc_softlimit_enabled_get() ? 1U : 0U;

    // ۷. آفست پراب (M851)
    for (uint8_t i = 0U; i < 3U; i++) { put_float(&out[57U + (i * 4U)], mc_probe_offset_get(i)); }

    // ۸. دمای حداقل اکستروژن و اکستروژن سرد (M302)
    put32(&out[69U], static_cast<uint32_t>(mc_extruder_min_temp_x10_get()));
    out[73U] = mc_extruder_cold_ok_get() ? 1U : 0U;

    // ۹. ضرایب PID هات‌اند
    uint32_t kp = 0U, ki = 0U, kd = 0U;
    mc_heater_ex_get_gains_x100(kp, ki, kd);
    put32(&out[74U], kp);
    put32(&out[78U], ki);
    put32(&out[82U], kd);

    // ۱۰. Linear Advance (Off 86)
    const uint32_t la_k_x1000 = static_cast<uint32_t>(lroundf(mc_la_k_get() * 1000.0f));
    put32(&out[86U], la_k_x1000);

    // ۱۱. S-curve (Off 90)
    out[90U] = mc_scurve_enabled_get() ? 1U : 0U;

    // ۱۲. Input shaping (Off 91..99)
    out[91U] = mc_shaper_enabled_get() ? 1U : 0U;
    put16(&out[92U], static_cast<uint16_t>(lroundf(mc_shaper_freq_get(0U) * 10.0f)));
    put16(&out[94U], static_cast<uint16_t>(lroundf(mc_shaper_freq_get(1U) * 10.0f)));
    put16(&out[96U], static_cast<uint16_t>(lroundf(mc_shaper_zeta_get(0U) * 1000.0f)));
    put16(&out[98U], static_cast<uint16_t>(lroundf(mc_shaper_zeta_get(1U) * 1000.0f)));

    // ۱۳. Bed Mesh (Off 100..207)
    out[100U] = mc_mesh_valid_get() ? 1U : 0U;
    out[101U] = mc_mesh_enabled_get() ? 1U : 0U;
    out[102U] = mc_mesh_nx_get();
    out[103U] = mc_mesh_ny_get();
    put32(&out[104U], static_cast<uint32_t>(lroundf(mc_mesh_fade_get() * 1000.0f)));

    uint16_t idx = 108U;
    for (uint8_t iy = 0U; iy < kMeshMaxPointsY; iy++) {
        for (uint8_t ix = 0U; ix < kMeshMaxPointsX; ix++) {
            put32(&out[idx], static_cast<uint32_t>(mc_mesh_point_get_um(ix, iy)));
            idx += 4U;
        }
    }

    return kPayloadLenV2;
}

uint8_t mc_cfg_check(const uint8_t* in, uint16_t len) {
    if (in == nullptr) { return 4U; }
    if ((len != kPayloadLenV1) && (len != kPayloadLenV2)) { return 4U; }

    const uint16_t ver = get16(&in[0]);
    if ((len == kPayloadLenV1) && (ver != kPayloadVersionV1)) { return 4U; }
    if ((len == kPayloadLenV2) && (ver != kPayloadVersionV2)) { return 4U; }
    if (get16(&in[2]) != len) { return 4U; }

    // ۱. بررسی M92
    for (uint8_t i = 0U; i < 4U; i++) {
        const float v = get_float(&in[4U + (i * 4U)]);
        if (std::isnan(v) || (v < kModeMinStepsPerMm) || (v > kModeMaxStepsPerMm)) { return 5U; }
    }

    // ۲. بررسی M203
    for (uint8_t i = 0U; i < 4U; i++) {
        const float v = get_float(&in[20U + (i * 4U)]);
        if (std::isnan(v) || (v < kMlimMinFeedMmS) || (v > kMlimMaxFeedMmS)) { return 5U; }
    }

    // ۳. بررسی M204
    for (uint8_t i = 0U; i < 3U; i++) {
        const float v = get_float(&in[36U + (i * 4U)]);
        if (std::isnan(v) || (v < kMlimMinAccMmS2) || (v > kMlimMaxAccMmS2)) { return 5U; }
    }

    // ۴. بررسی M205 S
    const float minfeed = get_float(&in[48U]);
    if (std::isnan(minfeed) || (minfeed < kMlimMinMinFeedMmS) || (minfeed > kMlimMaxMinFeedMmS)) { return 5U; }

    // ۵. بررسی M205 J
    const uint32_t jd_um = get32(&in[52U]);
    if ((jd_um < kPlanMinJunctionUm) || (jd_um > kPlanMaxJunctionUm)) { return 5U; }

    // ۶. بررسی M211 S
    if (in[56U] > 1U) { return 5U; }

    // ۷. بررسی M851
    for (uint8_t i = 0U; i < 3U; i++) {
        const float off = get_float(&in[57U + (i * 4U)]);
        if (!mc_probe_offset_valid(i, off)) { return 5U; }
    }

    // ۸. بررسی M302
    const int32_t min_t_x10 = static_cast<int32_t>(get32(&in[69U]));
    if ((min_t_x10 < 0) || (min_t_x10 > (kExMaxMinTempDeg * 10))) { return 5U; }
    if (in[73U] > 1U) { return 5U; }

    // ۹. بررسی PID
    const uint32_t kp_x100 = get32(&in[74U]);
    const uint32_t ki_x100 = get32(&in[78U]);
    const uint32_t kd_x100 = get32(&in[82U]);
    const float kp = static_cast<float>(kp_x100) / 100.0f;
    const float ki = static_cast<float>(ki_x100) / 100.0f;
    const float kd = static_cast<float>(kd_x100) / 100.0f;
    if (std::isnan(kp) || std::isnan(ki) || std::isnan(kd)) { return 5U; }
    if ((kp < 0.1f) || (kp > 1000.0f) || (ki <= 0.0f) || (ki >= 1000000.0f) || (kd <= 0.0f) || (kd >= 1000000.0f)) {
        return 5U;
    }

    // اگر نسخه 1 است، بقیه فیلدها وجود ندارند (در apply با پیش‌فرض پر می‌شوند)
    if (len == kPayloadLenV1) { return 0U; }

    // بررسی فیلدهای v2 (بخش‌های ۱۴.۱ تا ۱۴.۵)
    const float la_k = static_cast<float>(get32(&in[86U])) / 1000.0f;
    if (std::isnan(la_k) || (la_k < 0.0f) || (la_k > MC_LA_K_MAX)) { return 5U; }

    if (in[90U] > 1U) { return 5U; }
    if (in[91U] > 1U) { return 5U; }

    const float fx = static_cast<float>(get16(&in[92U])) / 10.0f;
    const float fy = static_cast<float>(get16(&in[94U])) / 10.0f;
    if (std::isnan(fx) || ((fx != 0.0f) && ((fx < MC_SHAPER_F_MIN_HZ) || (fx > MC_SHAPER_F_MAX_HZ)))) { return 5U; }
    if (std::isnan(fy) || ((fy != 0.0f) && ((fy < MC_SHAPER_F_MIN_HZ) || (fy > MC_SHAPER_F_MAX_HZ)))) { return 5U; }

    const float zx = static_cast<float>(get16(&in[96U])) / 1000.0f;
    const float zy = static_cast<float>(get16(&in[98U])) / 1000.0f;
    if (std::isnan(zx) || (zx < 0.0f) || (zx > 0.50f)) { return 5U; }
    if (std::isnan(zy) || (zy < 0.0f) || (zy > 0.50f)) { return 5U; }

    if (in[100U] > 1U) { return 5U; }
    if (in[101U] > 1U) { return 5U; }

    const uint8_t nx = in[102U];
    const uint8_t ny = in[103U];
    if ((nx < 2U) || (nx > kMeshMaxPointsX) || (ny < 2U) || (ny > kMeshMaxPointsY)) { return 5U; }

    const int32_t max_um = static_cast<int32_t>(MC_ZCOMP_MAX_MM * 1000.0f);
    uint16_t idx = 108U;
    for (uint8_t iy = 0U; iy < kMeshMaxPointsY; iy++) {
        for (uint8_t ix = 0U; ix < kMeshMaxPointsX; ix++) {
            const int32_t corr = static_cast<int32_t>(get32(&in[idx]));
            if ((corr < -max_um) || (corr > max_um)) { return 5U; }
            idx += 4U;
        }
    }

    return 0U;
}

bool mc_cfg_apply(const uint8_t* in, uint16_t len) {
    if (mc_cfg_check(in, len) != 0U) { return false; }

    // ۱. M92
    for (uint8_t i = 0U; i < 4U; i++) { (void)mc_mode_spmm_set(i, get_float(&in[4U + (i * 4U)])); }

    // ۲. M203
    for (uint8_t i = 0U; i < 4U; i++) { (void)mc_mlim_feed_set(i, get_float(&in[20U + (i * 4U)])); }

    // ۳. M204
    for (uint8_t i = 0U; i < 3U; i++) { (void)mc_mlim_acc_set(i, get_float(&in[36U + (i * 4U)])); }

    // ۴. M205 S
    (void)mc_mlim_minfeed_set(get_float(&in[48U]));

    // ۵. M205 J
    (void)mc_plan_jd_set(get32(&in[52U]));

    // ۶. M211 S
    mc_softlimit_enabled_set(in[56U] != 0U);

    // ۷. M851
    for (uint8_t i = 0U; i < 3U; i++) { (void)mc_probe_offset_set(i, get_float(&in[57U + (i * 4U)])); }

    // ۸. M302
    (void)mc_extruder_min_temp_x10_set(static_cast<int32_t>(get32(&in[69U])));
    mc_extruder_cold_ok_set(in[73U] != 0U);

    // ۹. PID
    mc_heater_ex_set_gains_x100(get32(&in[74U]), get32(&in[78U]), get32(&in[82U]));

    if (len == kPayloadLenV1) {
        // اعمال پیش‌فرض‌ها برای فیلدهای جدید Phase 14 هنگام بارگذاری نسخه 1
        (void)mc_la_k_set(MC_LA_K_DEFAULT);
        mc_scurve_enabled_set(MC_SCURVE_DEFAULT != 0);
        mc_shaper_enabled_set(true);
        (void)mc_shaper_set(0U, 0.0f, MC_SHAPER_ZETA_DEFAULT);
        (void)mc_shaper_set(1U, 0.0f, MC_SHAPER_ZETA_DEFAULT);
        mc_mesh_grid_clear();
        mc_mesh_enabled_set(false);
        (void)mc_mesh_fade_set(0.0f);
        return true;
    }

    // ۱۰. Linear Advance
    const float la_k = static_cast<float>(get32(&in[86U])) / 1000.0f;
    (void)mc_la_k_set(la_k);

    // ۱۱. S-curve
    mc_scurve_enabled_set(in[90U] != 0U);

    // ۱۲. Input shaping
    mc_shaper_enabled_set(in[91U] != 0U);
    const float fx = static_cast<float>(get16(&in[92U])) / 10.0f;
    const float fy = static_cast<float>(get16(&in[94U])) / 10.0f;
    const float zx = static_cast<float>(get16(&in[96U])) / 1000.0f;
    const float zy = static_cast<float>(get16(&in[98U])) / 1000.0f;
    (void)mc_shaper_set(0U, fx, zx);
    (void)mc_shaper_set(1U, fy, zy);

    // ۱۳. Bed Mesh
    const bool valid = (in[100U] != 0U);
    const bool enabled = (in[101U] != 0U);
    const float fade_mm = static_cast<float>(get32(&in[104U])) / 1000.0f;

    (void)mc_mesh_fade_set(fade_mm);

    uint16_t idx = 108U;
    for (uint8_t iy = 0U; iy < kMeshMaxPointsY; iy++) {
        for (uint8_t ix = 0U; ix < kMeshMaxPointsX; ix++) {
            const int32_t corr_um = static_cast<int32_t>(get32(&in[idx]));
            mc_mesh_point_set_um(ix, iy, corr_um);
            idx += 4U;
        }
    }
    if (valid) {
        mc_mesh_grid_commit_valid();
        mc_mesh_enabled_set(enabled);
    } else {
        mc_mesh_grid_clear();
        mc_mesh_enabled_set(false);
    }

    return true;
}

void mc_cfg_apply_defaults() {
    // ۱. M92
    for (uint8_t i = 0U; i < 4U; i++) { (void)mc_mode_spmm_set(i, kModeDefaultStepsPerMm[i]); }

    // ۲. M203
    (void)mc_mlim_feed_set(0U, kMlimDefaultFeedXMmS);
    (void)mc_mlim_feed_set(1U, kMlimDefaultFeedYMmS);
    (void)mc_mlim_feed_set(2U, kMlimDefaultFeedZMmS);
    (void)mc_mlim_feed_set(3U, kMlimDefaultFeedEMmS);

    // ۳. M204
    (void)mc_mlim_acc_set(0U, kMlimDefaultAccPrint);
    (void)mc_mlim_acc_set(1U, kMlimDefaultAccRetract);
    (void)mc_mlim_acc_set(2U, kMlimDefaultAccTravel);

    // ۴. M205 S
    (void)mc_mlim_minfeed_set(kMlimDefaultMinFeedMmS);

    // ۵. M205 J
    (void)mc_plan_jd_set(kPlanDefaultJunctionUm);

    // ۶. M211 S
    mc_softlimit_enabled_set(true);

    // ۷. M851
    (void)mc_probe_offset_set(0U, MC_PROBE_OFFSET_X_MM);
    (void)mc_probe_offset_set(1U, MC_PROBE_OFFSET_Y_MM);
    (void)mc_probe_offset_set(2U, MC_PROBE_OFFSET_Z_MM);

    // ۸. M302
    (void)mc_extruder_min_temp_x10_set(kExDefaultMinTempX10);
    mc_extruder_cold_ok_set(false);

    // ۹. PID
    mc_heater_ex_set_gains_x100(
        static_cast<uint32_t>((MC_HOTEND_PID_KP * 100.0f) + 0.5f),
        static_cast<uint32_t>((MC_HOTEND_PID_KI * 100.0f) + 0.5f),
        static_cast<uint32_t>((MC_HOTEND_PID_KD * 100.0f) + 0.5f)
    );

    // ۱۰. Linear Advance
    (void)mc_la_k_set(MC_LA_K_DEFAULT);

    // ۱۱. S-curve
    mc_scurve_enabled_set(MC_SCURVE_DEFAULT != 0);

    // ۱۲. Input shaping
    mc_shaper_enabled_set(true);
    (void)mc_shaper_set(0U, 0.0f, MC_SHAPER_ZETA_DEFAULT);
    (void)mc_shaper_set(1U, 0.0f, MC_SHAPER_ZETA_DEFAULT);

    // ۱۳. Bed Mesh
    mc_mesh_grid_clear();
    mc_mesh_enabled_set(false);
    (void)mc_mesh_fade_set(0.0f);
}

}  // namespace mc
