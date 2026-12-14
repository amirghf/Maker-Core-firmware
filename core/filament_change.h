#pragma once
// Filament change (M600 and M108 command - step 9.1).
// No ST header is included here.
#include <stdint.h>
#include "gcode_handlers.h"

#ifdef __cplusplus
extern "C" {
#endif

// Filament change debug variables (step 9.1)
extern volatile uint32_t mc_dbg_434_fchg_state;          // Read-only: current phase (0 Idle, 1 Heating, 2 Retract, 3 Park, 4 Unload, 5 WaitUser, 6 Reheat, 7 Load, 8 Purge, 9 Return)
extern volatile uint32_t mc_dbg_435_fchg_result;         // Read-only: last M600 result (0 pending, 1 success, 2 aborted by STOP/kill, 3 error)
extern volatile uint32_t mc_dbg_436_fchg_reason;         // Read-only: refusal/error reason (0 none, 1 killed, 2 not armed, 3 target temp too low/zero, 4 invalid parameter, 5 move refused, 6 heating failed, 7 another M600 active, 8 heater test mode)
extern volatile uint32_t mc_dbg_437_fchg_resume_src;     // Read-only: last accepted resume source (0 none, 1 display button, 2 START key, 3 M108)
extern volatile uint32_t mc_dbg_438_fchg_resume_cnt;     // Read-only: accepted resume count
extern volatile uint32_t mc_dbg_439_fchg_resume_refused; // Read-only: refused resume count because filament sensor reported empty
extern volatile uint32_t mc_dbg_440_fchg_run_cnt;        // Read-only: started M600 count (since power-on)
extern volatile uint32_t mc_dbg_441_fchg_cooled;         // Read-only: 1 = heater turned off during wait due to timeout
extern volatile uint32_t mc_dbg_442_fchg_wait_s;         // Read-only: seconds elapsed waiting for user
extern volatile uint32_t mc_dbg_443_fchg_beep_cnt;       // Read-only: reminder beep count
extern volatile uint32_t mc_dbg_444_fchg_start_key;      // Read-only: debounced START key state (1 = pressed, 0 = released)
extern volatile uint32_t mc_dbg_445_fchg_ignore_sensor;  // Read-write: 1 = ignore filament sensor during resume (default 0)
extern volatile uint32_t mc_dbg_446_fchg_tmo_s;          // Read-write: heater hold timeout in seconds (0 = from MC_FILCHG_HEATER_HOLD_S)

#ifdef __cplusplus
}

namespace mc {

// Initialize filament change module
void mc_filchg_init();

// Scheduler task (every 100 ms): updates debug variables
void mc_filchg_poll();

// Execute M600. Returns Busy until finished and does not block.
GcodeStatus mc_filchg_run(const GcodeCommand& cmd, bool first_call);

// Is M600 currently active? (not Idle)
bool mc_filchg_active();

// Current phase (0 to 9)
uint8_t mc_filchg_phase();

// Is it currently waiting for user (phase 5)?
bool mc_filchg_waiting_user();

// Is a resume request accepted now? (true only in WaitUser)
bool mc_filchg_can_resume();

// Resume request (src: 1 = display button, 2 = START key, 3 = M108)
void mc_filchg_resume_request(uint8_t src);

// Abort M600 (for quick stop and kill)
void mc_filchg_abort();

}  // namespace mc
#endif
