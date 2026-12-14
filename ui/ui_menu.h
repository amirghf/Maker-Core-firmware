#pragma once
// Menu list interface with encoder (step 8.7).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Menu debug variables (step 8.7)
extern volatile uint32_t mc_dbg_324_menu_sel_shown;   // خواندنی: اندیس آیتم هایلایت‌شده منو (0 to 8)
extern volatile uint32_t mc_dbg_325_menu_first_shown; // خواندنی: اندیس اولین ردیف قابل مشاهده در منو (0 to 4)
extern volatile uint32_t mc_dbg_326_menu_enter_cnt;   // خواندنی: تعداد اینترهای منو on آیتم‌های غیر BACK
extern volatile uint32_t mc_dbg_327_menu_enter_idx;   // خواندنی: اندیس آیتم آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_328_menu_force;       // نوشتنی: 0 = بی‌اثر; 1 = ورود به منو; 2 = برگشت به صفحه اصلی; 3 to 11 = انتخاب آیتم

#ifdef __cplusplus
}

namespace mc {

enum class MenuResult : uint8_t {
    Stay = 0,
    Back = 1,
    OpenMove = 2,
    OpenExtruder = 3,
    OpenBed = 4,
    OpenSensors = 5,
    OpenSd = 6,
    OpenOtg = 7,
    OpenAbout = 8,
    OpenDisplay = 9
};

// آمادگی منو برای نقاشی from اول (انتخاب = 0, اولین ردیف = 0, شروع نقاشی مرحله‌ای).
void mc_ui_menu_open();

// آمادگی منو با انتخاب آیتم مشخص (step 8.9).
void mc_ui_menu_open_at(uint8_t item_idx);

// Scheduler task for menu: renders a small piece per cycle or reads encoder input.
MenuResult mc_ui_menu_poll();

}  // namespace mc
#endif
