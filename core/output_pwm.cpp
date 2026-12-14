// Software PWM for heaters and fan (step 4.3). No ST header is included here.
#include "output_pwm.h"
#include "hal_gpio.h"
#include "hal_time.h"
#include "error.h"

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_out_arm          = 0;  // For testing: debug fan power applied only when 1, otherwise 0 (bed separated in step 4.5)
volatile uint32_t mc_dbg_out_ex_power     = 0;  // Unused since step 4.4; extruder heater set by PID
volatile uint32_t mc_dbg_out_fan_power    = 0;  // For testing: fan power (0 to 255)
volatile uint32_t mc_dbg_out_ex_on_ticks  = 0;  // On-ticks count in last full extruder cycle (out of 1000)
volatile uint32_t mc_dbg_out_bed_on_ticks = 0;  // On-ticks count in last full bed cycle (out of 10000)
volatile uint32_t mc_dbg_out_fan_on_ticks = 0;  // On-ticks count in last full fan cycle (out of 100)
volatile uint32_t mc_dbg_11_out_ex_pin    = 0;  // Real pin level of extruder heater (1 = HIGH)
volatile uint32_t mc_dbg_12_out_bed_pin   = 0;  // Real pin level of bed heater
volatile uint32_t mc_dbg_out_fan_pin      = 0;  // Real pin level of fan
volatile uint32_t mc_dbg_out_killed_seen  = 0;  // 1 = interrupt saw kill state and turned all off
volatile uint32_t mc_dbg_35_fan_power     = 0;  // Actually applied fan power (0 to 255)
}

namespace mc {
namespace {

uint8_t g_fan_gcode_power = 0;

struct Channel {
    PinId             pin;
    uint16_t          cycle_ticks;
    volatile uint16_t target_on;   // How many ticks per cycle to remain on
    volatile uint8_t  power;       // Last power (0 to 255)
    uint16_t          counter;     // Counter within cycle (ISR only)
    uint16_t          on_count;    // On-ticks in this cycle (ISR only)
    bool              level;       // Current pin level (ISR only)
    volatile uint16_t last_on;     // On-ticks in previous cycle
};

// Order must match OutputId
Channel g_ch[static_cast<uint8_t>(OutputId::Count)] = {
    { PinId::HeaterEx,    kHeaterExCycleTicks,  0, 0, 0, 0, false, 0 },
    { PinId::HeaterBed,   kHeaterBedCycleTicks, 0, 0, 0, 0, false, 0 },
    { PinId::FanFilament, kFanCycleTicks,       0, 0, 0, 0, false, 0 },
};
constexpr uint8_t kCount = static_cast<uint8_t>(OutputId::Count);
bool g_killed_seen = false;

// Called inside interrupt; must be very short (no float, no long loop).
void tick_hook() {
    if (mc_is_killed()) {
        for (uint8_t i = 0; i < kCount; ++i) {
            mc_gpio_write(g_ch[i].pin, false);
            g_ch[i].level = false;
        }
        if (!g_killed_seen) {
            g_killed_seen = true;
            mc_dbg_11_out_ex_pin   = mc_gpio_read(g_ch[0].pin) ? 1U : 0U;
            mc_dbg_12_out_bed_pin  = mc_gpio_read(g_ch[1].pin) ? 1U : 0U;
            mc_dbg_out_fan_pin     = mc_gpio_read(g_ch[2].pin) ? 1U : 0U;
            mc_dbg_out_killed_seen = 1U;
        }
        return;
    }
    for (uint8_t i = 0; i < kCount; ++i) {
        Channel& c = g_ch[i];
        const bool want = (c.counter < c.target_on);
        if (want != c.level) {
            mc_gpio_write(c.pin, want);
            c.level = want;
        }
        if (want) { c.on_count = static_cast<uint16_t>(c.on_count + 1U); }
        c.counter = static_cast<uint16_t>(c.counter + 1U);
        if (c.counter >= c.cycle_ticks) {
            c.last_on  = c.on_count;
            c.on_count = 0;
            c.counter  = 0;
        }
    }
}

uint8_t clamp_power(uint32_t v) {
    return (v > 255U) ? static_cast<uint8_t>(255U) : static_cast<uint8_t>(v);
}

}  // namespace

void mc_output_set(OutputId id, uint8_t power) {
    const uint8_t i = static_cast<uint8_t>(id);
    if (i >= kCount) { return; }
    Channel& c = g_ch[i];
    const uint32_t on = ((static_cast<uint32_t>(power) * c.cycle_ticks) + 127U) / 255U;
    c.power     = power;
    c.target_on = static_cast<uint16_t>(on);
}

uint8_t mc_output_get(OutputId id) {
    const uint8_t i = static_cast<uint8_t>(id);
    if (i >= kCount) { return 0; }
    return g_ch[i].power;
}

void mc_output_all_off() {
    for (uint8_t i = 0; i < kCount; ++i) {
        mc_output_set(static_cast<OutputId>(i), 0);
    }
}

void mc_output_init() {
    mc_output_all_off();
    mc_time_set_tick_hook(tick_hook);
}

void mc_output_poll() {
    // Fan: in test mode from debug, otherwise from G-code
    uint8_t fan = g_fan_gcode_power;
    if (mc_dbg_out_arm == 1U) { fan = clamp_power(mc_dbg_out_fan_power); }
    mc_output_set(OutputId::Fan, fan);
    mc_dbg_35_fan_power = fan;

    mc_dbg_out_ex_on_ticks  = g_ch[0].last_on;
    mc_dbg_out_bed_on_ticks = g_ch[1].last_on;
    mc_dbg_out_fan_on_ticks = g_ch[2].last_on;
    mc_dbg_11_out_ex_pin  = mc_gpio_read(g_ch[0].pin) ? 1U : 0U;
    mc_dbg_12_out_bed_pin = mc_gpio_read(g_ch[1].pin) ? 1U : 0U;
    mc_dbg_out_fan_pin    = mc_gpio_read(g_ch[2].pin) ? 1U : 0U;
}

void mc_fan_set(uint8_t power) { g_fan_gcode_power = power; }
uint8_t mc_fan_get() { return g_fan_gcode_power; }

}  // namespace mc
