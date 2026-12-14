#pragma once
// Initialize and read filament sensor with debounce (step 8.16.4). No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Filament sensor debug variables (step 8.16.4 and 9.3)
extern volatile uint32_t mc_dbg_406_fil_raw;     // Read-only: raw filament sensor pin level (0 = LOW, 1 = HIGH), unfiltered
extern volatile uint32_t mc_dbg_407_fil_empty;   // Read-only: result after debounce (1 = filament empty, 0 = filament present)
extern volatile uint32_t mc_dbg_408_fil_edges;   // Read-only: number of times stable level changed (since power-on)
extern volatile uint32_t mc_dbg_456_fil_run_en;   // Read-write: 1 runout detection enabled, 0 disabled (also changed via M412) (step 9.3)
extern volatile uint32_t mc_dbg_457_fil_run_edges; // Read-only: number of transitions from "present" to "empty" since power-on (step 9.3)

#ifdef __cplusplus
}

namespace mc {

// Initialize filament sensor and set pin mode with MC_UI_FIL_PULL_MODE
void mc_filament_init();

// Scheduler task (every 10 ms): reads pin and performs debouncing
void mc_filament_poll();

// Is filament empty? (stable level == MC_UI_FIL_EMPTY_LEVEL)
bool mc_filament_empty();

// Is filament runout detection enabled? (step 9.3)
bool mc_filament_runout_enabled();

// Consume pending filament runout event (clears flag if set and returns true) (step 9.3)
bool mc_filament_runout_take();

}  // namespace mc
#endif
