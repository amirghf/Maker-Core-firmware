#include "endstop.h"
#include "hal_gpio.h"
#include "hal_time.h"

// Debug variables; visible in CubeIDE with Live Expressions. Numbers are permanent.
// Masks: bit 0 = X, bit 1 = Y, bit 2 = Z.
extern "C" {
volatile uint32_t mc_dbg_189_es_raw_mask       = 0;  // Read-only: Raw pin levels (1 = HIGH). Real pins only, no fake endstop.
volatile uint32_t mc_dbg_190_es_stable_mask    = 0;  // Read-only: Stable state after debounce (1 = triggered). Fake endstop also affects this.
volatile uint32_t mc_dbg_191_es_hits_x         = 0;  // Read-only: X trigger count (released to pressed, after debounce)
volatile uint32_t mc_dbg_192_es_hits_y         = 0;  // Read-only: Y trigger count
volatile uint32_t mc_dbg_193_es_hits_z         = 0;  // Read-only: Z trigger count
volatile uint32_t mc_dbg_194_es_glitches       = 0;  // Read-only: Count of rejected transitions because level reverted before debounce completed
volatile uint32_t mc_dbg_195_es_fake_mask      = 0;  // Writable: Bits 0 to 2 (value 0 to 7) force sampled level of that axis to HIGH (fake endstop). 0 = off. Only lower 3 bits affect.
volatile uint32_t mc_dbg_196_es_fake_pulse_ms  = 0;  // Writable: Value 1 to 1000 = fake pulse of this duration (ms) on X. Self-clears to 0 after pulse completes. Values outside 1 to 1000 are ignored and zeroed.
volatile uint32_t mc_dbg_197_es_poll_runs      = 0;  // Read-only: Execution count of endstop polling task
volatile uint32_t mc_dbg_198_es_gap_max_ms     = 0;  // Read-only: Maximum interval between consecutive task executions (milliseconds)
}

namespace mc {
namespace {

// Order must be X, Y, Z (like kAxisX, kAxisY, kAxisZ).
constexpr PinId kPins[kEndstopAxes] = { PinId::LimitXMin, PinId::LimitYMin, PinId::LimitZMin };

constexpr uint32_t kPulseMaxMs = 1000U;   // Max fake pulse duration

volatile bool g_stable[kEndstopAxes] = { false, false, false };   // Stable state (also read from ISR, step 6.2)
bool     g_cand[kEndstopAxes]      = { false, false, false };   // Latest sampled level (transition candidate)
uint32_t g_since_ms[kEndstopAxes]  = { 0U, 0U, 0U };            // Timestamp when candidate started
uint32_t g_hits[kEndstopAxes]      = { 0U, 0U, 0U };
bool     g_raw[kEndstopAxes]       = { false, false, false };   // Latest raw pin level

bool     g_have_last   = false;   // Does previous execution exist?
uint32_t g_last_poll_ms = 0U;

bool     g_pulse_active   = false;   // Fake pulse in progress
uint32_t g_pulse_start_ms = 0U;
uint32_t g_pulse_len_ms   = 0U;

void refresh_masks() {
    uint32_t raw_mask = 0U;
    uint32_t stable_mask = 0U;
    for (uint8_t i = 0U; i < kEndstopAxes; ++i) {
        if (g_raw[i])    { raw_mask    |= (1U << i); }
        if (g_stable[i]) { stable_mask |= (1U << i); }
    }
    mc_dbg_189_es_raw_mask    = raw_mask;
    mc_dbg_190_es_stable_mask = stable_mask;
    mc_dbg_191_es_hits_x      = g_hits[0];
    mc_dbg_192_es_hits_y      = g_hits[1];
    mc_dbg_193_es_hits_z      = g_hits[2];
}

}  // namespace

void mc_endstop_init() {
    const uint32_t now = mc_millis();
    for (uint8_t i = 0U; i < kEndstopAxes; ++i) {
        const bool level = mc_gpio_read(kPins[i]);
        g_raw[i]      = level;
        g_stable[i]   = level;    // If pressed right now, stable = pressed (without incrementing hits)
        g_cand[i]     = level;
        g_since_ms[i] = now;
        g_hits[i]     = 0U;
    }
    g_have_last      = false;
    g_last_poll_ms   = 0U;
    g_pulse_active   = false;
    g_pulse_start_ms = 0U;
    g_pulse_len_ms   = 0U;
    mc_dbg_194_es_glitches      = 0U;
    mc_dbg_195_es_fake_mask     = 0U;
    mc_dbg_196_es_fake_pulse_ms = 0U;
    mc_dbg_197_es_poll_runs     = 0U;
    mc_dbg_198_es_gap_max_ms    = 0U;
    refresh_masks();
}

void mc_endstop_poll() {
    const uint32_t now = mc_millis();

    // Interval between consecutive executions (to know how late scheduler calls us)
    if (g_have_last) {
        const uint32_t gap = now - g_last_poll_ms;
        if (gap > mc_dbg_198_es_gap_max_ms) { mc_dbg_198_es_gap_max_ms = gap; }
    }
    g_last_poll_ms = now;
    g_have_last    = true;
    mc_dbg_197_es_poll_runs = mc_dbg_197_es_poll_runs + 1U;

    // Fake endstop (for testing without key press)
    uint32_t fake = mc_dbg_195_es_fake_mask & 0x7U;

    // Fake pulse on X: first execution after writing value starts pulse.
    // That same execution gets a HIGH sample, so pulse is never completely ignored.
    const uint32_t pulse_req = mc_dbg_196_es_fake_pulse_ms;
    if (!g_pulse_active && (pulse_req != 0U)) {
        if (pulse_req <= kPulseMaxMs) {
            g_pulse_active   = true;
            g_pulse_start_ms = now;
            g_pulse_len_ms   = pulse_req;
        } else {
            mc_dbg_196_es_fake_pulse_ms = 0U;   // Invalid value: refused
        }
    }
    if (g_pulse_active) {
        if ((now - g_pulse_start_ms) < g_pulse_len_ms) {
            fake |= 0x1U;   // Bit 0 = X
        } else {
            g_pulse_active = false;
            mc_dbg_196_es_fake_pulse_ms = 0U;
        }
    }

    for (uint8_t i = 0U; i < kEndstopAxes; ++i) {
        const bool pin = mc_gpio_read(kPins[i]);
        g_raw[i] = pin;
        const bool sample = pin || (((fake >> i) & 0x1U) != 0U);

        if (sample != g_cand[i]) {
            // Level changed. If previous candidate was not yet accepted, that change was short and is rejected.
            if (g_cand[i] != g_stable[i]) {
                mc_dbg_194_es_glitches = mc_dbg_194_es_glitches + 1U;
            }
            g_cand[i]     = sample;
            g_since_ms[i] = now;
        } else if ((g_cand[i] != g_stable[i]) && ((now - g_since_ms[i]) >= kEndstopDebounceMs)) {
            // Level remained stable long enough: transition accepted.
            g_stable[i] = g_cand[i];
            if (g_stable[i]) { g_hits[i] = g_hits[i] + 1U; }
        }
    }
    refresh_masks();
}

bool mc_endstop_raw(uint8_t axis) {
    if (axis >= kEndstopAxes) { return false; }
    return g_raw[axis];
}

bool mc_endstop_triggered(uint8_t axis) {
    if (axis >= kEndstopAxes) { return false; }
    return g_stable[axis];
}

uint32_t mc_endstop_hits(uint8_t axis) {
    if (axis >= kEndstopAxes) { return 0U; }
    return g_hits[axis];
}

}  // namespace mc
