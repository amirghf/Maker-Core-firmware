#pragma once
// Automatic response to filament runout (automatic M600 command - step 9.4).
// No ST header is included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Filament runout response debug variables (step 9.4)
extern volatile uint32_t mc_dbg_458_frun_last;     // Read-only: last decision (0 none, 1 M600 queued, 2 refused - not printing, 3 refused - change/load active, 4 refused - killed, 5 queue full, will retry)
extern volatile uint32_t mc_dbg_459_frun_trig_cnt; // Read-only: count of M600s queued by filament runout
extern volatile uint32_t mc_dbg_460_frun_ign_cnt;  // Read-only: count of ignored events
extern volatile uint32_t mc_dbg_463_frun_caused;   // Read-only: 1 = current or pending M600 was caused by filament runout

#ifdef __cplusplus
}

namespace mc {

// Initialize filament runout module
void mc_filrun_init();

// Scheduler task (every 100 ms): monitors filament runout events
void mc_filrun_poll();

// Was current or pending M600 caused by filament runout?
bool mc_filrun_caused();

// Abort flags (for quick stop)
void mc_filrun_abort();

}  // namespace mc
#endif
