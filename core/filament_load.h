#pragma once
// Filament load and unload (M701 and M702 command - step 9.2).
// No ST header is included here.
#include <stdint.h>
#include "gcode_handlers.h"

#ifdef __cplusplus
extern "C" {
#endif

// Filament load and unload debug variables (step 9.2)
extern volatile uint32_t mc_dbg_451_fld_state;      // Read-only: 0 Idle, 1 Heating, 2 Moving, 3 Purging
extern volatile uint32_t mc_dbg_452_fld_result;     // Read-only: last M701/M702 result (0 pending, 1 success, 2 aborted by STOP/kill, 3 error)
extern volatile uint32_t mc_dbg_453_fld_reason;     // Read-only: refusal/error reason (0 none, 1 killed, 2 not armed, 3 target temp too low/zero, 4 invalid parameter, 5 move refused, 6 heating failed, 7 another command active, 8 heater in test mode, 9 filament not detected)
extern volatile uint32_t mc_dbg_454_fld_load_cnt;   // Read-only: started M701 count
extern volatile uint32_t mc_dbg_455_fld_unload_cnt; // Read-only: started M702 count

#ifdef __cplusplus
}

namespace mc {

// Initialize filament load and unload module (step 9.2)
void mc_fload_init();

// Scheduler task (every 100 ms): updates debug variables
void mc_fload_poll();

// Execute M701 (is_load = true) or M702 (is_load = false).
GcodeStatus mc_fload_run(const GcodeCommand& cmd, bool first_call, bool is_load);

// Is M701/M702 currently active? (not Idle)
bool mc_fload_active();

// Abort M701/M702 (for quick stop and kill)
void mc_fload_abort();

}  // namespace mc
#endif
