#pragma once
// MW-X1 board information
#define MC_BOARD_MW_X1  1          // Board ID
#define MC_BOARD_NAME   "MW-X1"    // Board name for startup message

#include "../../config/mc_config.h"
#if (MC_BOARD_SELECTED != MC_BOARD_ID_MW_X1)
#error "config/mc_config.h برای برد دیگری تنظیم شده است؛ MC_BOARD_SELECTED با این پروژه (MW-X1) نمی‌خواند."
#endif
