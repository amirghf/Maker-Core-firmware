#pragma once
// کنترل چاپ: مدیریت متمرکز فرمان‌های START، PAUSE، STOP (بند ۱۲.۱۰).
// هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// متغیرهای دیباگ کنترل چاپ (بند ۱۲.۱۰)
extern volatile uint32_t mc_dbg_548_pctl_last_act;  // خواندنی: آخرین کار موفق: 0 هیچ، 1 start، 2 pause، 3 resume، 4 stop
extern volatile uint32_t mc_dbg_549_pctl_last_from; // خواندنی: منشأ آخرین کار: 1 صفحه، 2 کلید فیزیکی
extern volatile uint32_t mc_dbg_550_pctl_refuse;    // خواندنی: آخرین رد شدن: 0 هیچ، 1 Killed، 2 NoFile، 3 FilChange، 4 WrongState، 5 StartFailed، 6 PrepSensor، 7 NoFilament
extern volatile uint32_t mc_dbg_562_pctl_refuse_from; // خواندنی: منشأ آخرین رد شدن: 0 هیچ، 1 صفحه، 2 کلید فیزیکی

#ifdef __cplusplus
}

namespace mc {

enum class PctlFrom : uint8_t {
    Screen = 1,
    Key    = 2
};

enum class PctlResult : uint8_t {
    Ok          = 0,
    Killed      = 1,
    NoFile      = 2,
    FilChange   = 3,
    WrongState  = 4,
    StartFailed = 5,
    PrepSensor  = 6,
    NoFilament  = 7
};

PctlResult mc_pctl_start(PctlFrom from);
PctlResult mc_pctl_pause(PctlFrom from);
PctlResult mc_pctl_stop(PctlFrom from);

uint32_t   mc_pctl_refuse_seq();
PctlResult mc_pctl_last_refuse();
PctlFrom   mc_pctl_last_refuse_from();

}  // namespace mc
#endif
