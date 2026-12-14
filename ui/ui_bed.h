#pragma once
// UI HOT BED screen (step 8.10).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// HOT BED screen debug variables (step 8.10)
extern volatile uint32_t mc_dbg_340_bed_sel_shown;   // خواندنی: اندیس مورد فوکوس‌شده (0 to 3)
extern volatile uint32_t mc_dbg_341_bed_enter_cnt;   // خواندنی: تعداد اینترها on مورد غیر BACK
extern volatile uint32_t mc_dbg_342_bed_enter_idx;   // خواندنی: اندیس مورد آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_343_bed_force;       // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه داغ; 2 = برگشت به منو; 3 to 6 = فوکوس on مورد (مقدار - 3)

// HOT BED screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_384_bed_act_cnt;        // خواندنی: تعداد دفعاتی که دکمه‌ها واقعاً هدف هیتر بستر را عوض کردند
extern volatile uint32_t mc_dbg_385_bed_act_last_c;     // خواندنی: last target (C) set by buttons
extern volatile uint32_t mc_dbg_386_bed_act_refused;    // خواندنی: تعداد دفعاتی که دکمه به‌خاطر شرط ایمنی رد شد
extern volatile uint32_t mc_dbg_387_bed_act_en;         // نوشتنی: 0 = buttons do not modify heater (default 1)
extern volatile uint32_t mc_dbg_388_bed_refuse_reason;  // خواندنی: last refuse reason (0 = ندارد, 1 = حالت تست هیتر, 2 = kill, 3 = حالت fake روشن, 4 = کلید 387 صفر)

#ifdef __cplusplus
}

namespace mc {

enum class BedResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_bed_open();

// وظیفه زمان‌بند صفحه داغ: Renders a small piece per cycle or reads encoder input.
BedResult mc_ui_bed_poll();

}  // namespace mc
#endif
