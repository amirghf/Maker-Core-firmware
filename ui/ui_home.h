#pragma once
// صفحه اصلی رابط کاربری (step 8.2).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t mc_dbg_297_ui_fake_on;         // نوشتنی: 1 = مقدارهای ساختگی دما, هدف و وضعیت به‌جای واقعی
extern volatile int32_t  mc_dbg_298_ui_fake_noz_x10;     // نوشتنی: دمای فعلی اکسترودر ×10 (فقط وقتی fake روشن است). -9999 = سنسور خراب (step 8.9)
extern volatile int32_t  mc_dbg_299_ui_fake_bed_x10;     // نوشتنی: دمای فعلی بستر ×10 (فقط وقتی fake روشن است). -9999 = سنسور خراب (step 8.10)
extern volatile int32_t  mc_dbg_300_ui_fake_noz_tgt_x10; // نوشتنی: هدف اکسترودر ×10 (step 8.9)
extern volatile int32_t  mc_dbg_301_ui_fake_bed_tgt_x10; // نوشتنی: هدف بستر ×10 (step 8.10)
extern volatile uint32_t mc_dbg_304_ui_fake_fan_pct;      // نوشتنی: درصد فن 0 to 100 (فقط وقتی fake روشن است) (step 8.9)
extern volatile uint32_t mc_dbg_305_ui_fake_axis_en;     // نوشتنی: بیت 0 to 3 = فعال بودن X, Y, Z, E (فقط وقتی fake روشن است)
extern volatile uint32_t mc_dbg_323_ui_page;            // خواندنی: 0 = صفحه اصلی, 1 = منو (step 8.7), 2 = صفحه حرکت (step 8.8), 3 = صفحه اکسترودر (step 8.9), 4 = صفحه داغ (step 8.10), 5 = صفحه سنسورها (step 8.12), 6 = صفحه SD CARD (step 8.13), 7 = صفحه USB OTG (step 8.14), 8 = صفحه ABOUT (step 8.18), 9 = صفحه TOUCH CAL (step 8.15), 10 = صفحه DISPLAY (step 8.21), 11 = صفحه FILAMENT CHANGE (step 9.1), 12 = صفحه MESSAGE (step 10.1)
extern volatile uint32_t mc_dbg_359_ui_fake_print_pct;   // نوشتنی: درصد ساختگی چاپ 0 to 100 (فقط وقتی fake روشن است) (step 8.6)

// متغیرهای دیباگ عملکردهای صفحه اصلی (step 8.16.5)
extern volatile uint32_t mc_dbg_409_home_act_en;       // نوشتنی: 0 = دکمه‌های START و PAUSE و STOP و RESET هیچ کاری نمی‌کنند (پیش‌فرض 1)
extern volatile uint32_t mc_dbg_410_home_act_cnt;      // خواندنی: تعداد دفعاتی که دکمه‌ها واقعاً کاری انجام دادند
extern volatile uint32_t mc_dbg_411_home_act_last;     // خواندنی: اندیس آخرین دکمه موفق (0 = START, 1 = PAUSE, 2 = STOP, 3 = RESET; 255 = هنوز نشده)
extern volatile uint32_t mc_dbg_412_home_act_refused;  // خواندنی: تعداد دفعاتی که دکمه رد شد
extern volatile uint32_t mc_dbg_413_home_refuse_reason;// خواندنی: last refuse reason
extern volatile uint32_t mc_dbg_414_home_reset_dry;    // نوشتنی: 1 = دکمه RESET همه کار را می‌کند ولی ریست سخت‌افزاری نمی‌زند (برای تست); 0 = ریست واقعی (پیش‌فرض 0)
extern volatile uint32_t mc_dbg_415_home_moving_mask;  // خواندنی: بیت 0 to 3 = حرکت واقعی (یا fake) محور X, Y, Z, E
extern volatile uint32_t mc_dbg_416_home_fake_move;    // نوشتنی: بیت 0 to 3 = حرکت ساختگی X, Y, Z, E
// متغیرهای mc_dbg_362/370/371 (TOUCH CAL) در ui_tcal.h اعلان شده‌اند (step 8.15).


#ifdef __cplusplus
}

namespace mc {

constexpr uint32_t kUiPollMs = MC_UI_POLL_MS;

// step 8.15: وضعیت فشرده بودن دکمه انکودر در لحظه روشن شدن دستگاه
// (هسته آن را در mc_core_init_c پر می‌کند و UI برای ورود به صفحه TOUCH CAL می‌خواند).
extern bool g_enc_pressed_at_boot;

// راه‌اندfromی ماژول صفحه اصلی UI.
void mc_ui_init();

// وظیفه زمان‌بند صفحه اصلی UI (هر kUiPollMs میلی‌ثانیه).
// در هر دور فقط یک مرحله from قاب ثابت یا یک فیلد متغیر را نقاشی می‌کند.
void mc_ui_poll();

// هسته بعد from هر بار نمایش اسپلش این toبع را صدا می‌زند to نتیجه اسپلش به UI اعلام شود.
void mc_ui_notify_splash(uint32_t result);

}  // namespace mc
#endif
