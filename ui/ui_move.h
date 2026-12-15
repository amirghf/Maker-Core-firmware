#pragma once
// UI MOVE screen (step 8.8).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// MOVE screen debug variables (step 8.8)
extern volatile uint32_t mc_dbg_329_move_sel_shown;   // Read-only: Focused item index (0 to 12)
extern volatile uint32_t mc_dbg_330_move_enter_cnt;   // Read-only: Count of  on item  BACK and  STEP
extern volatile uint32_t mc_dbg_331_move_enter_idx;   // Read-only: Last enter item index (255 = and failed)
extern volatile uint32_t mc_dbg_332_move_force;       // Write-only: 0 = no effect; 1 = from  MOVE screen; 2 = return to menu; 3 to 15 = andand on item
extern volatile uint32_t mc_dbg_333_move_step_shown;  // Read-only: Display step: 0 = 0.1, 1 = 1 (default), 2 = 10

// MOVE screen action debug variables (step 8.16)
extern volatile uint32_t mc_dbg_395_mv_act_cnt;         // Read-only: Count of times buttons executed action
extern volatile uint32_t mc_dbg_396_mv_act_last;        // Read-only: Last successful button index (0 to 11; 255 = and failed)
extern volatile uint32_t mc_dbg_397_mv_act_refused;     // Read-only: Count of times button refused
extern volatile uint32_t mc_dbg_398_mv_act_en;          // Write-only: 0 = buttons do nothing (default 1)
extern volatile uint32_t mc_dbg_399_mv_refuse_reason;   // Read-only: last refuse reason
extern volatile int32_t  mc_dbg_400_mv_jog_last_um;     // Read-only:  move buttons ± and, ‌, to and
extern volatile uint32_t mc_dbg_555_ui_jog_block_cnt;  // Read-only: Count of rejected manual moves during print (step 12.12)

#ifdef __cplusplus
}

namespace mc {

enum class MoveResult : uint8_t {
    Stay = 0,
    Back = 1
};

// Start staged entry render and reset old clicks/enters.
void mc_ui_move_open();

// and ‌step MOVE screen: Renders a small piece per cycle or reads encoder input.
MoveResult mc_ui_move_poll();

}  // namespace mc
#endif
