#pragma once
// Heated bed control (step 4.5). Bang-bang method with hysteresis. No ST header is included here.
#include <stdint.h>
#include "temp_limits.h"

namespace mc {

// Heated bed target temp cap x10 (1200 = 120 deg). Derived from max temp (step 4.6).
constexpr int32_t kHeaterBedTargetCapX10 = kTempBedMaxX10 - kTempBedTargetBufferX10;   // 1200 = 120 deg (derived from max temp, step 4.6)
// Max allowed hysteresis x10 (100 = 10 deg)
constexpr int32_t kHeaterBedHystMaxX10 = 100;

enum class HeaterBedState : uint8_t {
    Off       = 0,   // Not armed or target is zero
    SensorBad = 1,   // Sensor invalid (open, short, or not ready)
    Heating   = 2,   // Heater on (power 255)
    Holding   = 3    // Control active but heater off
};

// Scheduler task (every 100 ms): determines bed heater power.
// Currently target and arming come from debug variables (changed in step 4.8).
void mc_heater_bed_poll();

// Is heated bed demanded? (armed and target > 0). For minimum temp protection (step 4.6).
bool mc_heater_bed_demanded();

// Applied target x10 (after cap). 0 means not armed or zero target. For step 4.7 protections.
int32_t mc_heater_bed_target_x10();

// Is heated bed in test mode? (mc_dbg_06_hbed_arm == 1). M140/M190 return error in this mode.
bool mc_heater_bed_test_mode();

// Sets G-code target (x10). Negative -> 0, above cap -> cap. Returns actual stored value.
int32_t mc_heater_bed_set_target_x10(int32_t t_x10);

}  // namespace mc
