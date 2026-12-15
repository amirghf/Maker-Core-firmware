#pragma once
// UI DISPLAY screen (step 8.21): setting  and display and  and and from and.
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// DISPLAY screen debug variables (step 8.21)
extern volatile uint32_t mc_dbg_424_disp_force;         // Write-only: 0 = no effect; 1 = from  screen; 2 = return to menu
extern volatile uint32_t mc_dbg_425_disp_sel_shown;     // Read-only: item andand‌ (0 = SCREEN OFF, 1 = MENU EXIT, 2 = BACK)
extern volatile uint32_t mc_dbg_426_disp_scr_off_s;     // Read-only: value   and display to  (0 = ‌and)
extern volatile uint32_t mc_dbg_427_disp_menu_exit_s;   // Read-only: value   and and from and to  (0 = ‌and)
extern volatile uint32_t mc_dbg_430_disp_store_state;   // Read-only: and save (0 idle, 1 in or, 2 and, 3 error)
extern volatile uint32_t mc_dbg_431_disp_store_result;  // Read-only:  result save or load (0 , 1 and, 2 error EEPROM, 3 and invalid, 4 verify and)
extern volatile uint32_t mc_dbg_432_disp_boot_src;      // Read-only: source values step and (0 = default and and and, 1 = from EEPROM, 2 = error and)
extern volatile uint32_t mc_dbg_433_disp_clear_force;   // Write-only: 1 = and EEPROM invalid and (for ;  and  ‌and)

#ifdef __cplusplus
}

namespace mc {

enum class DisplayResult : uint8_t {
    Stay = 0,
    Back = 1
};

// and  ‌ entry, and values  and and  ‌ and  .
void mc_ui_display_open();

// and screen DISPLAY: Renders a small piece per cycle or reads encoder and touch input.
DisplayResult mc_ui_display_poll();

// in  and mc_ui_poll call made ‌and (in  screen‌):  display  to ‌ and save‌    ‌.
void mc_ui_display_bg_poll();

}  // namespace mc
#endif
