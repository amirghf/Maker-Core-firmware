#pragma once
// Extruder heater PID autotune via relay method (step 4.9). No ST header is included here.
// Calculation and state machine only; returns power and does not touch output directly.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

enum class AutotuneState : uint8_t {
    Idle      = 0,   // Idle
    Heating   = 1,   // Initial heating with full power to target
    RelayLow  = 2,   // Relay low power (temp should decrease)
    RelayHigh = 3,   // Relay high power (temp should increase)
    Done      = 4,   // Complete; result ready and waiting for mc_autotune_release
    Failed    = 5    // Failed; reason in mc_autotune_fail
};

enum class AutotuneFail : uint8_t {
    None         = 0,
    OverTemp     = 1,   // Temp exceeded target by more than 20 deg
    Timeout      = 2,   // Total timeout expired
    Sensor       = 3,   // Sensor invalid
    GainsInvalid = 4    // Gains invalid or out of range
};

constexpr int32_t  kAutotuneMinTargetX10  = 500;    // Min allowed target x10 (50 deg)
constexpr uint8_t  kAutotuneCyclesDefault = MC_AUTOTUNE_CYCLES_DEFAULT;
constexpr uint8_t  kAutotuneCyclesMin     = 3;
constexpr uint8_t  kAutotuneCyclesMax     = 20;

struct AutotuneResult {
    float kp;
    float ki;
    float kd;
};

// Start tuning. target_x10 validated by M303 previously. cycles between kAutotuneCyclesMin and kAutotuneCyclesMax.
void mc_autotune_begin(int32_t target_x10, uint8_t cycles);

// Called every 100 ms from mc_heater_ex_poll. Returns power 0 to 255 for extruder heater.
// Returns 0 if autotune is not active.
uint8_t mc_autotune_step(bool have_temp, int32_t t_x10);

// Is autotune in progress? (Heating, RelayLow, or RelayHigh)
bool mc_autotune_active();
// Autotune target x10 when active, otherwise 0.
int32_t mc_autotune_target_x10();

AutotuneState mc_autotune_state();
AutotuneFail  mc_autotune_fail();
uint8_t mc_autotune_cycle();          // Completed cycles
uint8_t mc_autotune_cycles_total();   // Total requested cycles

// Latest calculated gains (after first completed cycle). false = cycle not completed yet.
bool mc_autotune_latest(AutotuneResult* out);

// Called after reading result (Done or Failed) and returns state machine to Idle.
void mc_autotune_release();

}  // namespace mc
