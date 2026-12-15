#pragma once
// UI USB OTG screen (step 8.14).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// USB OTG screen debug variables (step 8.14)
extern volatile uint32_t mc_dbg_354_otg_sel_shown;   // Read-only: Focused item index (0 to 2)
extern volatile uint32_t mc_dbg_355_otg_enter_cnt;   // Read-only: Count of  on item  BACK
extern volatile uint32_t mc_dbg_356_otg_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_357_otg_force;       // Write-only: 0 = no effect; 1 = from  screen; 2 = return to menu; 3 to 5 = andand on item (value - 3)
extern volatile uint32_t mc_dbg_358_otg_fake;        // Write-only:    screen USB OTG (Bit 7 = activation)

#ifdef __cplusplus
}

namespace mc {

enum class OtgResult : uint8_t {
    Stay   = 0,
    Back   = 1,
    Picked = 2
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_otg_open();

// and ‌step screen USB OTG: Renders a small piece per cycle or reads encoder input.
OtgResult mc_ui_otg_poll();

}  // namespace mc
#endif
