#pragma once
// UI HOT BED screen (step 8.10).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// HOT BED screen debug variables (step 8.10)
extern volatile uint32_t mc_dbg_340_bed_sel_shown;   // Read-only: Focused item index (0 to 3)
extern volatile uint32_t mc_dbg_341_bed_enter_cnt;   // Read-only: Count of  on item  BACK
extern volatile uint32_t mc_dbg_342_bed_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_343_bed_force;       // Write-only: 0 = no effect; 1 = from  HOT BED screen; 2 = return to menu; 3 to 6 = andand on item (value - 3)

// HOT BED screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_384_bed_act_cnt;        // Read-only: Count of times buttons modified bed heater target
extern volatile uint32_t mc_dbg_385_bed_act_last_c;     // Read-only: last target (C) set by buttons
extern volatile uint32_t mc_dbg_386_bed_act_refused;    // Read-only: Count of times button refused due to safety condition
extern volatile uint32_t mc_dbg_387_bed_act_en;         // Write-only: 0 = buttons do not modify heater (default 1)
extern volatile uint32_t mc_dbg_388_bed_refuse_reason;  // Read-only: last refuse reason (0 = , 1 =   , 2 = kill, 3 =  fake and, 4 =  387 )

#ifdef __cplusplus
}

namespace mc {

enum class BedResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_bed_open();

// and ‌step HOT BED screen: Renders a small piece per cycle or reads encoder input.
BedResult mc_ui_bed_poll();

}  // namespace mc
#endif
