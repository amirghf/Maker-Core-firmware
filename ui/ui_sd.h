#pragma once
// UI SD CARD screen (step 8.13).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// SD CARD screen debug variables (step 8.13)
extern volatile uint32_t mc_dbg_349_sd_sel_shown;   // Read-only: Focused item index (0 to 2)
extern volatile uint32_t mc_dbg_350_sd_enter_cnt;   // Read-only: Count of  on item  BACK
extern volatile uint32_t mc_dbg_351_sd_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_352_sd_force;       // Write-only: 0 = no effect; 1 = from  screen; 2 = return to menu; 3 to 5 = andand on item (value - 3)
extern volatile uint32_t mc_dbg_353_sd_fake;        // Write-only:    screen SD CARD (Bit 7 = activation)

#ifdef __cplusplus
}

namespace mc {

enum class SdResult : uint8_t {
    Stay   = 0,
    Back   = 1,
    Picked = 2
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_sd_open();

// and ‌step screen SD CARD: Renders a small piece per cycle or reads encoder input.
SdResult mc_ui_sd_poll();

}  // namespace mc
#endif
