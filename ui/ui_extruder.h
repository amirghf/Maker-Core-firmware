#pragma once
// UI EXTRUDER screen (step 8.9).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

//  with EXTRUDER screen (step 8.9)
extern volatile uint32_t mc_dbg_334_ex_sel_shown;   // Read-only: Focused item index (0 to 7)
extern volatile uint32_t mc_dbg_335_ex_enter_cnt;   // Read-only: Count of  on item  BACK and  chips
extern volatile uint32_t mc_dbg_336_ex_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_337_ex_force;       // Write-only: 0 = no effect; 1 = from  EXTRUDER screen; 2 = return to menu; 3 to 10 = andand on item (value - 3)
extern volatile uint32_t mc_dbg_338_ex_feed_shown;  // Read-only: Display step chip index (0 to 2)
extern volatile uint32_t mc_dbg_339_ex_fake_rule;   // Write-only: 0 = and and HOT RULE; 1 = display «and»; 2 = display «and»

// EXTRUDER screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_389_ex_act_cnt;         // Read-only: Count of times buttons executed action
extern volatile uint32_t mc_dbg_390_ex_act_last;        // Read-only:   button and (0 = and failed, 1 = HEAT, 2 = COOL, 3 = FEED negative, 4 = FEED positive, 5 = HOT RULE, 6 = FAN)
extern volatile uint32_t mc_dbg_391_ex_act_refused;     // Read-only: Count of times that button to‌   or    
extern volatile uint32_t mc_dbg_392_ex_act_en;          // Write-only: 0 = buttons do nothing (default 1)
extern volatile uint32_t mc_dbg_393_ex_refuse_reason;   // Read-only: last refuse reason
extern volatile int32_t  mc_dbg_394_ex_feed_last_x10;   // Read-only:  FEED and, ‌, in  ‌

#ifdef __cplusplus
}

namespace mc {

enum class ExtruderResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_extruder_open();

// and ‌step EXTRUDER screen: Renders a small piece per cycle or reads encoder input.
ExtruderResult mc_ui_extruder_poll();

}  // namespace mc
#endif
