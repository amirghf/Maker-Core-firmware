#pragma once
// Endstop reading (step 6.1): min endstops for X, Y, and Z.
// All three are NC: released = LOW, pressed or wire disconnected = HIGH.
// This module only reads, debounces, and counts; not connected to motion or G-code.
// Steps 6.2 and 6.3 use mc_endstop_triggered.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint8_t  kEndstopAxes       = 3U;   // X=0, Y=1, Z=2 (like kAxisX, kAxisY, kAxisZ)
constexpr uint32_t kEndstopPollMs     = 1U;   // Scheduler task period (milliseconds)
constexpr uint32_t kEndstopDebounceMs = MC_ENDSTOP_DEBOUNCE_MS; // Minimum level stability duration to accept transition (milliseconds)

// Called once at initialization.
void mc_endstop_init();
// Scheduler task (every kEndstopPollMs): reads pins, updates debouncing and debug variables.
void mc_endstop_poll();

// Instantaneous raw pin level (HIGH = true). Invalid axis index (not 0 to 2) -> false.
bool mc_endstop_raw(uint8_t axis);
// Stable state after debounce: true = endstop triggered (or wire disconnected). Invalid axis index -> false.
bool mc_endstop_triggered(uint8_t axis);
// Count of times this axis endstop transitioned from released to pressed (after debounce). Invalid axis index -> 0.
uint32_t mc_endstop_hits(uint8_t axis);

}  // namespace mc
