#pragma once
// UI SENSORS screen (step 8.12).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// SENSORS screen debug variables (step 8.12)
extern volatile uint32_t mc_dbg_344_sen_sel_shown;   // Read-only: Focused item index (0 to 4)
extern volatile uint32_t mc_dbg_345_sen_enter_cnt;   // Read-only: Count of  on item  BACK
extern volatile uint32_t mc_dbg_346_sen_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_347_sen_force;       // Write-only: 0 = no effect; 1 = from  SENSORS screen; 2 = return to menu; 3 to 7 = andand on item (value - 3)
extern volatile uint32_t mc_dbg_348_sen_fake;        // Write-only:    SENSORS screen, ‌  step p-12 (Bit 7 = activation)

// SENSORS screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_401_sen_act_cnt;         // Read-only: Count of times buttons executed action
extern volatile uint32_t mc_dbg_402_sen_act_last;        // Read-only: Last successful button index (0 = DEPLOY, 1 = STOW, 2 = TEST, 3 = ALM CLR; 255 = and failed)
extern volatile uint32_t mc_dbg_403_sen_act_refused;     // Read-only: Count of times button refused
extern volatile uint32_t mc_dbg_404_sen_act_en;          // Write-only: 0 = buttons do nothing (default 1)
extern volatile uint32_t mc_dbg_405_sen_refuse_reason;   // Read-only: last refuse reason

#ifdef __cplusplus
}

namespace mc {

enum class SensorsResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and discard old clicks/enters.
void mc_ui_sensors_open();

// and ‌step SENSORS screen: Renders a small piece per cycle or reads encoder input.
SensorsResult mc_ui_sensors_poll();

}  // namespace mc
#endif
