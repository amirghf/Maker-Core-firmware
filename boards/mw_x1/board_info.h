#pragma once
// MW-X1 board information
#define MC_BOARD_MW_X1  1          // Board ID
#define MC_BOARD_NAME   "MW-X1"    // Board name for startup message

#include "../../config/mc_config.h"
#if (MC_BOARD_SELECTED != MC_BOARD_ID_MW_X1)
#error "config/mc_config.h is set for another board; MC_BOARD_SELECTED does not match this project (MW-X1)."
#endif
