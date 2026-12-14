#pragma once
// UI SENSORS screen (step 8.12).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// SENSORS screen debug variables (step 8.12)
extern volatile uint32_t mc_dbg_344_sen_sel_shown;   // خواندنی: اندیس مورد فوکوس‌شده (0 to 4)
extern volatile uint32_t mc_dbg_345_sen_enter_cnt;   // خواندنی: تعداد اینترها on مورد غیر BACK
extern volatile uint32_t mc_dbg_346_sen_enter_idx;   // خواندنی: اندیس مورد آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_347_sen_force;       // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه سنسورها; 2 = برگشت به منو; 3 to 7 = فوکوس on مورد (مقدار - 3)
extern volatile uint32_t mc_dbg_348_sen_fake;        // نوشتنی: حالت ساختگی ظاهر صفحه سنسورها, بیت‌ها طبق بند پ-12 (Bit 7 = activation)

// SENSORS screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_401_sen_act_cnt;         // خواندنی: تعداد دفعاتی که دکمه‌ها واقعاً کاری انجام دادند
extern volatile uint32_t mc_dbg_402_sen_act_last;        // خواندنی: اندیس آخرین دکمه موفق (0 = DEPLOY, 1 = STOW, 2 = TEST, 3 = ALM CLR; 255 = هنوز نشده)
extern volatile uint32_t mc_dbg_403_sen_act_refused;     // خواندنی: تعداد دفعاتی که دکمه رد شد
extern volatile uint32_t mc_dbg_404_sen_act_en;          // نوشتنی: 0 = buttons do nothing (default 1)
extern volatile uint32_t mc_dbg_405_sen_refuse_reason;   // خواندنی: last refuse reason

#ifdef __cplusplus
}

namespace mc {

enum class SensorsResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_sensors_open();

// وظیفه زمان‌بند صفحه سنسورها: Renders a small piece per cycle or reads encoder input.
SensorsResult mc_ui_sensors_poll();

}  // namespace mc
#endif
