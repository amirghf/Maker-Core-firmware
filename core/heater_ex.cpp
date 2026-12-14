// Extruder heater PID control (step 4.4 and 4.9). No ST header is included here.
#include "heater_ex.h"
#include "../config/mc_config.h"
#include "pid.h"
#include "pid_autotune.h"
#include "thermistor.h"
#include "output_pwm.h"

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_03_hex_arm           = 0;      // For testing: extruder heater PID works only when 1
volatile int32_t  mc_dbg_01_hex_target_x10    = 0;      // For testing: target temp x10 (2000 = 200.0 deg); zero or negative = off
volatile uint32_t mc_dbg_39_hex_kp_x100       = static_cast<uint32_t>((MC_HOTEND_PID_KP * 100.0f) + 0.5f);   // Kp x100 (from config/mc_config.h); modified by M303 with U1
volatile uint32_t mc_dbg_40_hex_ki_x100       = static_cast<uint32_t>((MC_HOTEND_PID_KI * 100.0f) + 0.5f);   // Ki x100 (from config/mc_config.h); modified by M303 with U1
volatile uint32_t mc_dbg_41_hex_kd_x100       = static_cast<uint32_t>((MC_HOTEND_PID_KD * 100.0f) + 0.5f);  // Kd x100 (from config/mc_config.h); modified by M303 with U1
volatile uint32_t mc_dbg_13_hex_state         = 0;      // State: 0=Off 1=SensorBad 2=FullOn 3=Active(PID) 4=CutOff 5=Tuning
volatile uint32_t mc_dbg_14_hex_power         = 0;      // Power calculated by PID (0 to 255)
volatile int32_t  mc_dbg_hex_target_applied_x10 = 0;    // Actually applied target (after cap); 0 when off
volatile int32_t  mc_dbg_hex_i_x10            = 0;      // Integral term x10
volatile int32_t  mc_dbg_hex_d_x100           = 0;      // Temp derivative x100 (deg/s)
volatile int32_t  mc_dbg_hex_d_min_x100       = 0;      // Min (most negative) derivative seen since last arm
volatile uint32_t mc_dbg_hex_power_max        = 0;      // Max power seen since last arm
volatile int32_t  mc_dbg_33_gc_ex_target_x10 = 0;      // Extruder target set via M104 or M109 (x10); 0 = off
}

namespace mc {
namespace {

Pid g_pid;
constexpr float kPidDtS = 0.1f;   // Equal to task period (100 ms)
int32_t g_gcode_target_x10 = 0;   // G-code target (x10)

// Effective target: during autotune (M303) autotune target, in test mode from debug, otherwise from G-code. Then capped. Zero means off.
int32_t effective_target_x10() {
    int32_t t = 0;
    if (mc_autotune_active()) {
        t = mc_autotune_target_x10();
    } else {
        t = (mc_dbg_03_hex_arm == 1U) ? mc_dbg_01_hex_target_x10 : g_gcode_target_x10;
    }
    if (t > kHeaterExTargetCapX10) { t = kHeaterExTargetCapX10; }
    return (t > 0) ? t : 0;
}

// Zero power, reset PID and record state
void set_off(HeaterExState st) {
    g_pid.reset();
    mc_output_set(OutputId::HeaterEx, 0);
    mc_dbg_13_hex_state = static_cast<uint32_t>(st);
    mc_dbg_14_hex_power = 0U;
    mc_dbg_hex_i_x10    = 0;
    mc_dbg_hex_d_x100   = 0;
}

}  // namespace

void mc_heater_ex_poll() {
    mc_dbg_33_gc_ex_target_x10 = g_gcode_target_x10;

    // PID autotune (M303, step 4.9): power is set by autotuner and normal PID does not run.
    // Step 4.6 and 4.7 protections remain active (autotune target is visible via mc_heater_ex_target_x10).
    if (mc_autotune_active()) {
        int32_t ta = 0;
        const bool ok_a = mc_temp_get_x10(AdcChannel::TempExtruder, &ta);
        const uint8_t pa = mc_autotune_step(ok_a, ta);
        mc_output_set(OutputId::HeaterEx, pa);
        mc_dbg_13_hex_state = static_cast<uint32_t>(HeaterExState::Tuning);
        mc_dbg_14_hex_power = pa;
        mc_dbg_hex_target_applied_x10 = mc_autotune_target_x10();
        g_pid.reset();
        return;
    }

    const int32_t target = effective_target_x10();

    // Zero target: off. Max counters cleared so each power-on starts fresh.
    if (target <= 0) {
        mc_dbg_hex_target_applied_x10 = 0;
        mc_dbg_hex_d_min_x100 = 0;
        mc_dbg_hex_power_max  = 0U;
        set_off(HeaterExState::Off);
        return;
    }
    mc_dbg_hex_target_applied_x10 = target;

    int32_t t_x10 = 0;
    if (!mc_temp_get_x10(AdcChannel::TempExtruder, &t_x10)) {
        set_off(HeaterExState::SensorBad);   // Sensor invalid: heater off
        return;
    }

    PidGains g = {};
    g.kp = static_cast<float>(mc_dbg_39_hex_kp_x100) / 100.0f;
    g.ki = static_cast<float>(mc_dbg_40_hex_ki_x100) / 100.0f;
    g.kd = static_cast<float>(mc_dbg_41_hex_kd_x100) / 100.0f;

    PidRegion region = PidRegion::Active;
    const float out_f = g_pid.update(g, static_cast<float>(target) / 10.0f,
                                     static_cast<float>(t_x10) / 10.0f, kPidDtS, &region);
    const uint8_t power = static_cast<uint8_t>(out_f + 0.5f);
    mc_output_set(OutputId::HeaterEx, power);

    HeaterExState st = HeaterExState::Active;
    if (region == PidRegion::FullOn) { st = HeaterExState::FullOn; }
    if (region == PidRegion::CutOff) { st = HeaterExState::CutOff; }
    mc_dbg_13_hex_state = static_cast<uint32_t>(st);
    mc_dbg_14_hex_power = power;
    mc_dbg_hex_i_x10 = static_cast<int32_t>(g_pid.integral() * 10.0f);
    const int32_t d100 = static_cast<int32_t>(g_pid.derivative() * 100.0f);
    mc_dbg_hex_d_x100 = d100;
    if (d100 < mc_dbg_hex_d_min_x100) { mc_dbg_hex_d_min_x100 = d100; }
    if (power > mc_dbg_hex_power_max) { mc_dbg_hex_power_max = power; }
}

bool mc_heater_ex_demanded() {
    return effective_target_x10() > 0;
}

int32_t mc_heater_ex_target_x10() {
    return effective_target_x10();
}

bool mc_heater_ex_test_mode() {
    return mc_dbg_03_hex_arm == 1U;
}

int32_t mc_heater_ex_set_target_x10(int32_t t_x10) {
    if (t_x10 < 0) { t_x10 = 0; }
    if (t_x10 > kHeaterExTargetCapX10) { t_x10 = kHeaterExTargetCapX10; }
    g_gcode_target_x10 = t_x10;
    mc_dbg_33_gc_ex_target_x10 = t_x10;
    return t_x10;
}

void mc_heater_ex_set_gains_x100(uint32_t kp_x100, uint32_t ki_x100, uint32_t kd_x100) {
    mc_dbg_39_hex_kp_x100 = kp_x100;
    mc_dbg_40_hex_ki_x100 = ki_x100;
    mc_dbg_41_hex_kd_x100 = kd_x100;
}

void mc_heater_ex_get_gains_x100(uint32_t& kp_x100, uint32_t& ki_x100, uint32_t& kd_x100) {
    kp_x100 = mc_dbg_39_hex_kp_x100;
    ki_x100 = mc_dbg_40_hex_ki_x100;
    kd_x100 = mc_dbg_41_hex_kd_x100;
}


}  // namespace mc
