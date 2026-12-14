#pragma once
// Builds temperature report string like Marlin and M155 auto-reporting (step 4.8). No ST headers included here.
#include <stdint.h>

namespace mc {

// Builds string: "T:25.0 /0.0 B:25.0 /0.0 @:0 B@:0" (no ok and no newline).
// T extruder temp, after / target, B bed, @ extruder heater power (0 to 255), B@ bed power.
// Writes 0.0 for temperature if sensor is invalid. Returns written length. cap = buffer size.
uint16_t mc_temp_report_build(char* dst, uint16_t cap);

// Auto-report interval in seconds (0 = off). From M155.
void mc_temp_autoreport_set(uint8_t seconds);

// Scheduler task (every 100 ms): Sends a report line without ok if interval has elapsed.
void mc_temp_autoreport_poll();

}  // namespace mc
