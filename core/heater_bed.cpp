// Heated bed control (step 4.5). No ST header is included here.
#include "heater_bed.h"
#include "thermistor.h"
#include "output_pwm.h"

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_06_hbed_arm             = 0;    // For testing: bed control works only when 1
volatile int32_t  mc_dbg_04_hbed_target_x10      = 0;    // For testing: target temp x10 (600 = 60.0 deg); zero or negative = off
volatile int32_t  mc_dbg_hbed_target_applied_x10 = 0;    // Actually applied target (after cap); 0 when off
volatile uint32_t mc_dbg_hbed_hyst_x10           = 20;   // For testing: hysteresis x10 (20 = 2.0 deg)
volatile uint32_t mc_dbg_15_hbed_state           = 0;    // State: 0=Off 1=SensorBad 2=Heating 3=Holding
volatile uint32_t mc_dbg_16_hbed_power           = 0;    // Calculated power (0 or 255)
volatile int32_t  mc_dbg_34_gc_bed_target_x10    = 0;    // Bed target set via M140 or M190 (x10); 0 = off
}

namespace mc {
namespace {

bool g_heating = false;   // Hysteresis latch state: true = heater on
int32_t g_gcode_target_x10 = 0;   // G-code target (x10)

// Effective target: in test mode from debug, otherwise from G-code. Then capped. Zero means off.
int32_t effective_target_x10() {
    int32_t t = (mc_dbg_06_hbed_arm == 1U) ? mc_dbg_04_hbed_target_x10 : g_gcode_target_x10;
    if (t > kHeaterBedTargetCapX10) { t = kHeaterBedTargetCapX10; }
    return (t > 0) ? t : 0;
}

// Zero power, clear hysteresis latch and record state
void set_off(HeaterBedState st) {
    g_heating = false;
    mc_output_set(OutputId::HeaterBed, 0);
    mc_dbg_15_hbed_state = static_cast<uint32_t>(st);
    mc_dbg_16_hbed_power = 0U;
}

}  // namespace

void mc_heater_bed_poll() {
    const int32_t target = effective_target_x10();
    mc_dbg_34_gc_bed_target_x10 = g_gcode_target_x10;

    // Not armed or zero target: off
    if (target <= 0) {
        mc_dbg_hbed_target_applied_x10 = 0;
        set_off(HeaterBedState::Off);
        return;
    }
    mc_dbg_hbed_target_applied_x10 = target;

    int32_t t_x10 = 0;
    if (!mc_temp_get_x10(AdcChannel::TempBed, &t_x10)) {
        set_off(HeaterBedState::SensorBad);   // Sensor invalid: heater off
        return;
    }

    int32_t hyst = static_cast<int32_t>(mc_dbg_hbed_hyst_x10);
    if (hyst > kHeaterBedHystMaxX10) { hyst = kHeaterBedHystMaxX10; }

    if (t_x10 >= (target + hyst)) {
        g_heating = false;
    } else if (t_x10 <= (target - hyst)) {
        g_heating = true;
    }   // Between limits: previous state maintained

    const uint8_t power = g_heating ? static_cast<uint8_t>(255U) : static_cast<uint8_t>(0U);
    mc_output_set(OutputId::HeaterBed, power);
    mc_dbg_15_hbed_state = static_cast<uint32_t>(g_heating ? HeaterBedState::Heating : HeaterBedState::Holding);
    mc_dbg_16_hbed_power = power;
}

bool mc_heater_bed_demanded() {
    return effective_target_x10() > 0;
}

int32_t mc_heater_bed_target_x10() {
    return effective_target_x10();
}

bool mc_heater_bed_test_mode() {
    return mc_dbg_06_hbed_arm == 1U;
}

int32_t mc_heater_bed_set_target_x10(int32_t t_x10) {
    if (t_x10 < 0) { t_x10 = 0; }
    if (t_x10 > kHeaterBedTargetCapX10) { t_x10 = kHeaterBedTargetCapX10; }
    g_gcode_target_x10 = t_x10;
    mc_dbg_34_gc_bed_target_x10 = t_x10;
    return t_x10;
}

}  // namespace mc
