#pragma once
// Monitoring "printing" state (step 9.4). No ST header is included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Print state debug variables (step 9.4)
extern volatile uint32_t mc_dbg_461_frun_print_act;  // Read-only: 1 = currently considered "printing"
extern volatile uint32_t mc_dbg_462_frun_fake_print; // Read-write: 1 = force "printing" true (for testing)

#ifdef __cplusplus
}

namespace mc {

// Initialize print state module
void mc_print_init();

// Scheduler task (every 100 ms): updates debug variables
void mc_print_poll();

// Notify "printing move accepted just now"
void mc_print_note_extrusion();

// Is the machine currently "printing"?
bool mc_print_active();

}  // namespace mc
#endif
