#pragma once
// UI USB OTG screen (step 8.14).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// USB OTG screen debug variables (step 8.14)
extern volatile uint32_t mc_dbg_354_otg_sel_shown;   // خواندنی: اندیس مورد فوکوس‌شده (0 to 2)
extern volatile uint32_t mc_dbg_355_otg_enter_cnt;   // خواندنی: تعداد اینترها on مورد غیر BACK
extern volatile uint32_t mc_dbg_356_otg_enter_idx;   // خواندنی: اندیس مورد آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_357_otg_force;       // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه; 2 = برگشت به منو; 3 to 5 = فوکوس on مورد (مقدار - 3)
extern volatile uint32_t mc_dbg_358_otg_fake;        // نوشتنی: حالت ساختگی ظاهر صفحه USB OTG (Bit 7 = activation)

#ifdef __cplusplus
}

namespace mc {

enum class OtgResult : uint8_t {
    Stay   = 0,
    Back   = 1,
    Picked = 2
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_otg_open();

// وظیفه زمان‌بند صفحه USB OTG: Renders a small piece per cycle or reads encoder input.
OtgResult mc_ui_otg_poll();

}  // namespace mc
#endif
