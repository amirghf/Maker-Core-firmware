#pragma once
// Endstop guard (step 6.2). Stop execution occurs inside step generator ISR (step_gen.cpp).
// After each stop, this module clears queue and rebuilds logical position from actual steps.
// No ST headers are included here.
#include <stdint.h>

namespace mc {

constexpr uint32_t kEguardPollMs = 1U;   // Scheduler task period (milliseconds)

// Called once at initialization.
void mc_eguard_init();
// Scheduler task: processes new stop if occurred and not yet processed. Calling multiple times is safe.
void mc_eguard_poll();
// Stores offset between "logical position in steps" and "actual steps" for all four axes (required for G92).
// Call only when motion queue is empty (mc_mq_busy() returns false).
void mc_eguard_snapshot();
// Rebuilds logical position of all four axes from actual steps and stored offset (same as mc_eguard_poll does after a stop).
// Used for G28 when it errors and clears queue. Call only when motion queue is empty.
void mc_eguard_resync();

}  // namespace mc
