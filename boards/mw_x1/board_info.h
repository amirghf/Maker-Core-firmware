#pragma once
// اطلاعات برد MW-X1
#define MC_BOARD_MW_X1  1          // شناسه برد
#define MC_BOARD_NAME   "MW-X1"    // نام برد برای پیام شروع

#include "../../config/mc_config.h"
#if (MC_BOARD_SELECTED != MC_BOARD_ID_MW_X1)
#error "config/mc_config.h برای برد دیگری تنظیم شده است؛ MC_BOARD_SELECTED با این پروژه (MW-X1) نمی‌خواند."
#endif
