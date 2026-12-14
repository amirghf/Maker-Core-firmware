#pragma once
// UI MOVE screen (step 8.8).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// MOVE screen debug variables (step 8.8)
extern volatile uint32_t mc_dbg_329_move_sel_shown;   // خواندنی: اندیس مورد فوکوس‌شده (0 to 12)
extern volatile uint32_t mc_dbg_330_move_enter_cnt;   // خواندنی: تعداد اینترها on مورد غیر BACK و غیر STEP
extern volatile uint32_t mc_dbg_331_move_enter_idx;   // خواندنی: اندیس مورد آخرین اینتر (255 = هنوز نشده)
extern volatile uint32_t mc_dbg_332_move_force;       // نوشتنی: 0 = بی‌اثر; 1 = بfrom کردن صفحه حرکت; 2 = برگشت به منو; 3 to 15 = فوکوس on مورد
extern volatile uint32_t mc_dbg_333_move_step_shown;  // خواندنی: Display step: 0 = 0.1, 1 = 1 (default), 2 = 10

// MOVE screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_395_mv_act_cnt;         // خواندنی: تعداد دفعاتی که دکمه‌ها واقعاً کاری انجام دادند
extern volatile uint32_t mc_dbg_396_mv_act_last;        // خواندنی: اندیس آخرین دکمه موفق (0 to 11; 255 = هنوز نشده)
extern volatile uint32_t mc_dbg_397_mv_act_refused;     // خواندنی: تعداد دفعاتی که دکمه رد شد
extern volatile uint32_t mc_dbg_398_mv_act_en;          // نوشتنی: 0 = buttons do nothing (default 1)
extern volatile uint32_t mc_dbg_399_mv_refuse_reason;   // خواندنی: last refuse reason
extern volatile int32_t  mc_dbg_400_mv_jog_last_um;     // خواندنی: آخرین حرکت دکمه‌های ± محورها, علامت‌دار, به میکرومتر
extern volatile uint32_t mc_dbg_555_ui_jog_block_cnt;  // خواندنی: تعداد حرکت دستی ردشده به‌خاطر چاپ (step 12.12)

#ifdef __cplusplus
}

namespace mc {

enum class MoveResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and reset old clicks/enters.
void mc_ui_move_open();

// وظیفه زمان‌بند صفحه حرکت: Renders a small piece per cycle or reads encoder input.
MoveResult mc_ui_move_poll();

}  // namespace mc
#endif
