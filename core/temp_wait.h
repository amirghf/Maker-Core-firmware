#pragma once
// Wait for temperature to reach target (M109 and M190, step 4.8). Non-blocking: single check per call.
// No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

enum class WaitHeater : uint8_t {
    Extruder = 0,
    Bed      = 1
};

constexpr int32_t  kWaitWindowX10   = MC_TEMP_WAIT_WINDOW_C * 10;   // Window in +-degrees (from config/mc_config.h)
constexpr uint32_t kWaitResidencyMs = MC_TEMP_WAIT_RESIDENCY_MS;  // Must stay continuously inside window for this duration
constexpr uint32_t kWaitReportMs    = 1000U;    // Temperature report line every 1 second

// Starts waiting. target_x10 is the applied target (clamped) and > 0.
// wait_cooling = false (S command): "reached" means temp >= target - window (above target counts as reached).
// wait_cooling = true (R command): "reached" means |temp - target| <= window.
void mc_temp_wait_begin(WaitHeater heater, int32_t target_x10, bool wait_cooling);

// Called from command task. true = wait finished (or no wait in progress).
// Sends "T:... /... B:... /... @:... B@:... W:?" line (without ok) to host every 1 second.
bool mc_temp_wait_poll();

// Is a wait operation currently in progress?
bool mc_temp_wait_active();

// Aborts currently active wait operation.
void mc_temp_wait_abort();

}  // namespace mc
