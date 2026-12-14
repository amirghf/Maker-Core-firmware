#pragma once
// UI SD CARD screen (step 8.13).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// SD CARD screen debug variables (step 8.13)
extern volatile uint32_t mc_dbg_349_sd_sel_shown;   // خواندنی: اندیس مورد فوکوس‌شده (0 to 2)
extern volatile uint32_t mc_dbg_350_sd_enter_cnt;   // خواندنی: تعداد اینترها on مورد غیر BACK
extern volatile uint32_t mc_dbg_351_sd_enter_idx;   // خواندنی: اندیس مورد آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_352_sd_force;       // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه; 2 = برگشت به منو; 3 to 5 = فوکوس on مورد (مقدار - 3)
extern volatile uint32_t mc_dbg_353_sd_fake;        // نوشتنی: حالت ساختگی ظاهر صفحه SD CARD (Bit 7 = activation)

#ifdef __cplusplus
}

namespace mc {

enum class SdResult : uint8_t {
    Stay   = 0,
    Back   = 1,
    Picked = 2
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_sd_open();

// وظیفه زمان‌بند صفحه SD CARD: Renders a small piece per cycle or reads encoder input.
SdResult mc_ui_sd_poll();

}  // namespace mc
#endif
