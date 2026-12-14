#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Command dispatcher debug variables (defined in gcode_dispatch.cpp)
extern volatile uint32_t mc_dbg_disp_letter; // Letter code of last command taken
extern volatile uint32_t mc_dbg_disp_number; // Command number of last command taken

#ifdef __cplusplus
}

namespace mc {

// Called every main loop cycle (period 0).
void mc_dispatch_poll();

// Is a command currently running? (for M400 etc. in subsequent steps)
bool mc_dispatch_busy();

bool mc_dispatch_active_is_host();

// Aborts the command currently running in the dispatcher.
void mc_dispatch_abort();

}  // namespace mc
#endif
