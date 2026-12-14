#pragma once
// UI ABOUT screen (step 8.18).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ABOUT screen debug variables (step 8.18)
extern volatile uint32_t mc_dbg_360_about_sel_shown; // خواندنی: اندیس مورد فوکوس‌شده (همیشه 0 = BACK)
extern volatile uint32_t mc_dbg_361_about_force;     // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه; 2 = برگشت به منو

#ifdef __cplusplus
}

namespace mc {

enum class AboutResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_about_open();

// وظیفه زمان‌بند صفحه ABOUT: Renders a small piece per cycle or reads encoder input.
AboutResult mc_ui_about_poll();

}  // namespace mc
#endif
