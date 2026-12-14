#pragma once
// Software PWM for extruder heater, bed heater, and fan (step 4.3). No ST header is included here.
// Power for each output is 0 to 255. PWM is generated inside 100-microsecond interrupt (time hook).
#include <stdint.h>
namespace mc {
enum class OutputId : uint8_t {
    HeaterEx  = 0,   // Extruder heater
    HeaterBed = 1,   // Bed heater
    Fan       = 2,   // Fan
    Count     = 3
};
// PWM cycle duration in 100-microsecond ticks
constexpr uint16_t kHeaterExCycleTicks  = 1000;    // 100 ms
constexpr uint16_t kHeaterBedCycleTicks = 10000;   // 1 s
constexpr uint16_t kFanCycleTicks       = 100;     // 10 ms (100 Hz)
// Registers hook and turns all outputs to zero. Call once after mc_time_init.
void mc_output_init();
// Sets output power (0 to 255). Invalid index ignored.
void mc_output_set(OutputId id, uint8_t power);
// Last set power (invalid index -> 0).
uint8_t mc_output_get(OutputId id);
// Sets all outputs to zero.
void mc_output_all_off();
// Scheduler task (every 100 ms): updates debug variables and (temporarily) gets fan power from debug variables. Extruder heater controlled via PID (step 4.4) and bed heater via heater_bed (step 4.5).
void mc_output_poll();
// Fan power from G-code (M106 and M107), 0 to 255. In fan test mode (mc_dbg_out_arm == 1) debug power takes priority.
void mc_fan_set(uint8_t power);
uint8_t mc_fan_get();
}  // namespace mc
