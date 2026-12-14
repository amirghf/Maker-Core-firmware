#pragma once
// Extruder heater PID control (step 4.4 and 4.9). No ST header is included here.
#include <stdint.h>
#include "temp_limits.h"

namespace mc {

// Target temp cap x10 (2600 = 260 deg). Derived from max temp (step 4.6).
constexpr int32_t kHeaterExTargetCapX10 = kTempExMaxX10 - kTempExTargetBufferX10;   // 2600 = 260 deg (derived from max temp, step 4.6)

enum class HeaterExState : uint8_t {
    Off       = 0,   // Not armed or target is zero
    SensorBad = 1,   // Sensor invalid (open, short, or not ready)
    FullOn    = 2,   // Far below target: full power
    Active    = 3,   // PID active
    CutOff    = 4,   // Far above target: zero power
    Tuning    = 5    // PID autotune (M303) in progress (step 4.9)
};

// Scheduler task (every 100 ms): sets extruder heater power from PID.
// Currently target and arming come from debug variables (changed in step 4.8).
void mc_heater_ex_poll();

// Is extruder heater demanded? (armed and target > 0). For minimum temp protection (step 4.6).
bool mc_heater_ex_demanded();

// Applied target x10 (after cap). 0 means not armed or zero target. For step 4.7 protections.
int32_t mc_heater_ex_target_x10();

// Is extruder heater in test mode? (mc_dbg_03_hex_arm == 1). M104/M109 return error in this mode.
bool mc_heater_ex_test_mode();

// Sets G-code target (x10). Negative -> 0, above cap -> cap. Returns actual stored value.
int32_t mc_heater_ex_set_target_x10(int32_t t_x10);

// Sets PID gains (x100; e.g. 2000 = 20.00). For M303 with U1 (step 4.9). Persists until reset; non-volatile saving is step 7.3.
void mc_heater_ex_set_gains_x100(uint32_t kp_x100, uint32_t ki_x100, uint32_t kd_x100);

// Gets current PID gains (x100; e.g. 2000 = 20.00) (step 7.3)
void mc_heater_ex_get_gains_x100(uint32_t& kp_x100, uint32_t& ki_x100, uint32_t& kd_x100);


}  // namespace mc
