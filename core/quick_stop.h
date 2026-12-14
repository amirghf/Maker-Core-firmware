#pragma once
// STOP (steps 8.16.5, 9.2, and 10.14): Quick stop motion, clear queues, turn off heaters and fan, and disable motors.
// No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Quick stop debug variable (step 10.14)
extern volatile uint32_t mc_dbg_489_qstop_sync_cnt; // Read-only: Number of times logical position was rebuilt from real steps after quick stop

#ifdef __cplusplus
}

namespace mc {

// STOP: Moves and queues are aborted, logical position is rebuilt, extruder and bed heaters and fan are turned off, and motors are disabled.
void mc_quick_stop();

}  // namespace mc
#endif
