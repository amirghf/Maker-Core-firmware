#pragma once
// کلیدهای فیزیکی START و STOP (بند ۱۲.۱۰).
// هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// متغیرهای دیباگ کلیدهای فیزیکی (بند ۱۲.۱۰)
extern volatile uint32_t mc_dbg_551_key_start_cnt; // خواندنی: تعداد فشردن‌های پذیرفته‌شده کلید START
extern volatile uint32_t mc_dbg_552_key_stop_cnt;  // خواندنی: تعداد فشردن‌های پذیرفته‌شده کلید STOP
extern volatile uint32_t mc_dbg_553_key_start_lvl; // خواندنی: سطح خام پین START (0 = فشرده)
extern volatile uint32_t mc_dbg_554_key_stop_lvl;  // خواندنی: سطح خام پین STOP (0 = فشرده)

#ifdef __cplusplus
}

namespace mc {

void mc_keys_init();
void mc_keys_poll();

uint32_t mc_keys_activity_seq();

}  // namespace mc
#endif
