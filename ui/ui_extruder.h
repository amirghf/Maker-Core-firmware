#pragma once
// صفحه اکسترودر رابط کاربری (step 8.9).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// متغیرهای دیباگ صفحه اکسترودر (step 8.9)
extern volatile uint32_t mc_dbg_334_ex_sel_shown;   // خواندنی: اندیس مورد فوکوس‌شده (0 to 7)
extern volatile uint32_t mc_dbg_335_ex_enter_cnt;   // خواندنی: تعداد اینترها on مورد غیر BACK و غیر چیپ‌ها
extern volatile uint32_t mc_dbg_336_ex_enter_idx;   // خواندنی: اندیس مورد آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_337_ex_force;       // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه اکسترودر; 2 = برگشت به منو; 3 to 10 = فوکوس on مورد (مقدار - 3)
extern volatile uint32_t mc_dbg_338_ex_feed_shown;  // خواندنی: اندیس چیپ گام نمایشی (0 to 2)
extern volatile uint32_t mc_dbg_339_ex_fake_rule;   // نوشتنی: 0 = وضعیت واقعی HOT RULE; 1 = نمایش «روشن»; 2 = نمایش «خاموش»

// EXTRUDER screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_389_ex_act_cnt;         // خواندنی: تعداد دفعاتی که دکمه‌ها واقعاً کاری انجام دادند
extern volatile uint32_t mc_dbg_390_ex_act_last;        // خواندنی: کد آخرین دکمه موفق (0 = هنوز نشده, 1 = HEAT, 2 = COOL, 3 = FEED منفی, 4 = FEED مثبت, 5 = HOT RULE, 6 = FAN)
extern volatile uint32_t mc_dbg_391_ex_act_refused;     // خواندنی: تعداد دفعاتی که دکمه به‌خاطر شرط ایمنی یا شرط اجرا رد شد
extern volatile uint32_t mc_dbg_392_ex_act_en;          // نوشتنی: 0 = buttons do nothing (default 1)
extern volatile uint32_t mc_dbg_393_ex_refuse_reason;   // خواندنی: last refuse reason
extern volatile int32_t  mc_dbg_394_ex_feed_last_x10;   // خواندنی: آخرین FEED موفق, علامت‌دار, در دهم میلی‌متر

#ifdef __cplusplus
}

namespace mc {

enum class ExtruderResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_extruder_open();

// وظیفه زمان‌بند صفحه اکسترودر: Renders a small piece per cycle or reads encoder input.
ExtruderResult mc_ui_extruder_poll();

}  // namespace mc
#endif
