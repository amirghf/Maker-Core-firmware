#pragma once
// Menu list interface with encoder (step 8.7).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Menu debug variables (step 8.7)
extern volatile uint32_t mc_dbg_324_menu_sel_shown;   // Read-only: Highlighted menu item index (0 to 8)
extern volatile uint32_t mc_dbg_325_menu_first_shown; // Read-only: First visible row index in menu (0 to 4)
extern volatile uint32_t mc_dbg_326_menu_enter_cnt;   // Read-only: Count of  and on ‌  BACK
extern volatile uint32_t mc_dbg_327_menu_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_328_menu_force;       // Write-only: 0 = no effect; 1 = enter menu; 2 = return to HOME screen; 3 to 11 = select 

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

//  and for  from and (select = 0, and  = 0, and  ‌).
void mc_ui_menu_open();

//  and with select   (step 8.9).
void mc_ui_menu_open_at(uint8_t item_idx);

// Scheduler task for menu: renders a small piece per cycle or reads encoder input.
MenuResult mc_ui_menu_poll();

}  // namespace mc
#endif
