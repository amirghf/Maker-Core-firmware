// پیاده‌سازی ماژول Input shaping (بند ۱۴.۴) + متغیرهای دیباگ ۶۰۴ تا ۶۱۱.
#include "input_shaper.h"
#include <cmath>

extern "C" {
volatile uint32_t mc_dbg_604_is_state      = 0;  // 0 خاموش، 1 روشن و بیکار، 2 در حال اجرا، 3 در حال تخلیه (tail)
volatile uint32_t mc_dbg_605_is_x_hz_x10   = 0;  // فرکانس X (هرتز * 10)
volatile uint32_t mc_dbg_606_is_y_hz_x10   = 0;  // فرکانس Y (هرتز * 10)
volatile uint32_t mc_dbg_607_is_delay_us_x = 0;  // تأخیر delta X (میکروثانیه)
volatile uint32_t mc_dbg_608_is_queue_max  = 0;  // بیشترین پالس تأخیری همزمان در بافر
volatile uint32_t mc_dbg_609_is_tail_cnt   = 0;  // تعداد دفعات تخلیه tail
volatile uint32_t mc_dbg_610_is_overflow   = 0;  // تعداد overflow بافر (به‌علاوه پالس‌های پاک‌شده هنگام توقف)
volatile uint32_t mc_dbg_611_is_enable     = 1;  // 1 = عادی (پیش‌فرض)، 0 = تست
}

namespace mc {
namespace {

bool  g_shaper_enabled = true;
float g_freq_hz[2]     = { 0.0f, 0.0f };   // 0 = X, 1 = Y
float g_zeta[2]        = { MC_SHAPER_ZETA_DEFAULT, MC_SHAPER_ZETA_DEFAULT };

uint32_t g_delay_us[2] = { 0U, 0U };
uint32_t g_a1_q16[2]   = { 65536U, 65536U };
uint32_t g_a2_q16[2]   = { 0U, 0U };

void update_axis_params(uint8_t axis) {
    const float f = g_freq_hz[axis];
    const float z = g_zeta[axis];

    if ((f < MC_SHAPER_F_MIN_HZ) || (f > MC_SHAPER_F_MAX_HZ)) {
        g_delay_us[axis] = 0U;
        g_a1_q16[axis]   = 65536U;
        g_a2_q16[axis]   = 0U;
        return;
    }

    const float sqrt_z = sqrtf(1.0f - (z * z));
    const float delta_s = 1.0f / (2.0f * f * sqrt_z);
    g_delay_us[axis] = static_cast<uint32_t>(lroundf(delta_s * 1000000.0f));

    const float k = expf(-z * 3.14159265f / sqrt_z);
    const float a1 = 1.0f / (1.0f + k);
    const float a2 = k / (1.0f + k);

    g_a1_q16[axis] = static_cast<uint32_t>(lroundf(a1 * 65536.0f));
    g_a2_q16[axis] = 65536U - g_a1_q16[axis];
}

}  // namespace

void mc_shaper_init() {
    g_shaper_enabled = true;
    g_freq_hz[0] = 0.0f;
    g_freq_hz[1] = 0.0f;
    g_zeta[0]    = MC_SHAPER_ZETA_DEFAULT;
    g_zeta[1]    = MC_SHAPER_ZETA_DEFAULT;

    update_axis_params(0U);
    update_axis_params(1U);

    mc_dbg_604_is_state      = 0U;
    mc_dbg_605_is_x_hz_x10   = 0U;
    mc_dbg_606_is_y_hz_x10   = 0U;
    mc_dbg_607_is_delay_us_x = 0U;
    mc_dbg_608_is_queue_max  = 0U;
    mc_dbg_609_is_tail_cnt   = 0U;
    mc_dbg_610_is_overflow   = 0U;
    mc_dbg_611_is_enable     = 1U;
}

bool mc_shaper_enabled_get() {
    return g_shaper_enabled && (mc_dbg_611_is_enable != 0U);
}

void mc_shaper_enabled_set(bool enable) {
    g_shaper_enabled = enable;
}

float mc_shaper_freq_get(uint8_t axis) {
    if (axis > 1U) { return 0.0f; }
    return g_freq_hz[axis];
}

float mc_shaper_zeta_get(uint8_t axis) {
    if (axis > 1U) { return 0.0f; }
    return g_zeta[axis];
}

bool mc_shaper_set(uint8_t axis, float freq_hz, float zeta) {
    if (axis > 1U) { return false; }
    if (std::isnan(freq_hz) || std::isnan(zeta)) { return false; }
    if ((freq_hz != 0.0f) && ((freq_hz < MC_SHAPER_F_MIN_HZ) || (freq_hz > MC_SHAPER_F_MAX_HZ))) { return false; }
    if ((zeta < 0.0f) || (zeta > 0.50f)) { return false; }

    g_freq_hz[axis] = freq_hz;
    g_zeta[axis]    = zeta;
    update_axis_params(axis);
    return true;
}

void mc_shaper_poll() {
    mc_dbg_605_is_x_hz_x10   = static_cast<uint32_t>(lroundf(g_freq_hz[0] * 10.0f));
    mc_dbg_606_is_y_hz_x10   = static_cast<uint32_t>(lroundf(g_freq_hz[1] * 10.0f));
    mc_dbg_607_is_delay_us_x = g_delay_us[0];
}

// توابع كمكی داخلی برای وقفه step_gen
uint32_t mc_shaper_delay_us(uint8_t axis) {
    if (axis > 1U) { return 0U; }
    return g_delay_us[axis];
}

uint32_t mc_shaper_a1_q16(uint8_t axis) {
    if (axis > 1U) { return 65536U; }
    return g_a1_q16[axis];
}

uint32_t mc_shaper_a2_q16(uint8_t axis) {
    if (axis > 1U) { return 0U; }
    return g_a2_q16[axis];
}

}  // namespace mc
