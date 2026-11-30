#pragma once
// موتور مشترک انتخاب فایل (بند ۱۲.۸).
// فقط از هدرهای core و hal استفاده می‌کند. هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>
#include "../hal/hal_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

// متغیرهای دیباگ موتور انتخاب فایل (بند ۱۲.۸)
extern volatile uint32_t mc_dbg_539_fsel_total;     // خواندنی: تعداد فایل‌های G-code فهرست جاری
extern volatile uint32_t mc_dbg_540_fsel_cursor;    // خواندنی: اندیس فایل هایلایت‌شده (از 0)؛ 255 = BACK
extern volatile uint32_t mc_dbg_541_fsel_pick_cnt;  // خواندنی: تعداد انتخاب‌های موفق فایل
extern volatile uint32_t mc_dbg_542_fsel_pick_res;  // خواندنی: نتیجه آخرین انتخاب: 0 هنوز نشده، 1 موفق، 2 باز نشد، 3 درایو مانت نیست، 4 چاپ فعال است
extern volatile uint32_t mc_dbg_543_fsel_vol;       // خواندنی: درایو صفحه باز: 0 هیچ، 1 SD، 2 USB

#ifdef __cplusplus
}

namespace mc {

enum class FselResult : uint8_t {
    Stay   = 0,
    Back   = 1,
    Picked = 2
};

// شروع صفحه انتخاب فایل
void mc_ui_fsel_open(FsVolume v, const char* title, uint16_t accent_color);

// وظیفه زمان‌بند موتور انتخاب فایل
FselResult mc_ui_fsel_poll();

}  // namespace mc
#endif
