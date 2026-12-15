#pragma once
// UI HOME screen (step 8.2).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t mc_dbg_297_ui_fake_on;         // Write-only: 1 = values  ,  and and to‌ and
extern volatile int32_t  mc_dbg_298_ui_fake_noz_x10;     // Write-only:   andin ×10 ( and fake and ). -9999 = and  (step 8.9)
extern volatile int32_t  mc_dbg_299_ui_fake_bed_x10;     // Write-only:    ×10 ( and fake and ). -9999 = and  (step 8.10)
extern volatile int32_t  mc_dbg_300_ui_fake_noz_tgt_x10; // Write-only:  andin ×10 (step 8.9)
extern volatile int32_t  mc_dbg_301_ui_fake_bed_tgt_x10; // Write-only:   ×10 (step 8.10)
extern volatile uint32_t mc_dbg_304_ui_fake_fan_pct;      // Write-only: in  0 to 100 ( and fake and ) (step 8.9)
extern volatile uint32_t mc_dbg_305_ui_fake_axis_en;     // Write-only:  0 to 3 =  and X, Y, Z, E ( and fake and )
extern volatile uint32_t mc_dbg_323_ui_page;            // Read-only: 0 = HOME screen, 1 = and (step 8.7), 2 = MOVE screen (step 8.8), 3 = EXTRUDER screen (step 8.9), 4 = HOT BED screen (step 8.10), 5 = SENSORS screen (step 8.12), 6 = screen SD CARD (step 8.13), 7 = screen USB OTG (step 8.14), 8 = screen ABOUT (step 8.18), 9 = screen TOUCH CAL (step 8.15), 10 = screen DISPLAY (step 8.21), 11 = screen FILAMENT CHANGE (step 9.1), 12 = screen MESSAGE (step 10.1)
extern volatile uint32_t mc_dbg_359_ui_fake_print_pct;   // Write-only: in  print 0 to 100 ( and fake and ) (step 8.6)

//  with  HOME screen (step 8.16.5)
extern volatile uint32_t mc_dbg_409_home_act_en;       // Write-only: 0 = buttons START and PAUSE and STOP and RESET   ‌ (default 1)
extern volatile uint32_t mc_dbg_410_home_act_cnt;      // Read-only: Count of times buttons executed action
extern volatile uint32_t mc_dbg_411_home_act_last;     // Read-only: Last successful button index (0 = START, 1 = PAUSE, 2 = STOP, 3 = RESET; 255 = and failed)
extern volatile uint32_t mc_dbg_412_home_act_refused;  // Read-only: Count of times button refused
extern volatile uint32_t mc_dbg_413_home_refuse_reason;// Read-only: last refuse reason
extern volatile uint32_t mc_dbg_414_home_reset_dry;    // Write-only: 1 = button RESET    ‌ and  ‌ beeps (for ); 0 =  and (default 0)
extern volatile uint32_t mc_dbg_415_home_moving_mask;  // Read-only:  0 to 3 = move and (or fake) and X, Y, Z, E
extern volatile uint32_t mc_dbg_416_home_fake_move;    // Write-only:  0 to 3 = move  X, Y, Z, E
//  mc_dbg_362/370/371 (TOUCH CAL) in ui_tcal.h declared ‌ (step 8.15).


#ifdef __cplusplus
}

namespace mc {

constexpr uint32_t kUiPollMs = MC_UI_POLL_MS;

// step 8.15: and  and button andin in instant and  machine
// (core   in mc_core_init_c filled ‌ and UI for enter screen TOUCH CAL ‌and).
extern bool g_enc_pressed_at_boot;

// ‌from and HOME screen UI.
void mc_ui_init();

// and ‌step HOME screen UI ( kUiPollMs ‌).
// in  and    from   or      ‌.
void mc_ui_poll();

// core  from  with display splash  to  call beeps to result splash to UI  and.
void mc_ui_notify_splash(uint32_t result);

}  // namespace mc
#endif
