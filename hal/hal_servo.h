#pragma once
// Board-independent servo interface (step 6.5): 50 Hz pulse with adjustable width. No ST headers included here.
#include <stdint.h>

namespace mc {

// Allowed pulse width range (microseconds)
constexpr uint32_t kServoMinPulseUs = 400U;
constexpr uint32_t kServoMaxPulseUs = 2600U;

// Starts servo pulse with width pulse_us (between kServoMinPulseUs and kServoMaxPulseUs) and 20ms period.
// Invalid width = false and no pulse is output. If pulse is already running, only width is updated.
bool mc_servo_start(uint32_t pulse_us);
// Stops pulse and sets servo pin to safe state (output LOW). Has no effect if not running.
void mc_servo_stop();
// Is pulse currently running?
bool mc_servo_active();
// Current pulse width (microseconds); 0 if not running.
uint32_t mc_servo_pulse_us();
// Updates servo layer debug variables (called from BLTouch module).
void mc_servo_debug_poll();

}  // namespace mc
