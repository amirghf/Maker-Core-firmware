#pragma once
// Stepper idle automatic driver cutoff for quiet operation (step 16.4).
// No ST headers included here.
#include <stdint.h>

namespace mc {

// Initializes stepper idle service
void mc_idle_init();

// Scheduler task (every MC_IDLE_POLL_MS): monitors motion/activity and turns off idle motor drivers
void mc_idle_poll();

}  // namespace mc
