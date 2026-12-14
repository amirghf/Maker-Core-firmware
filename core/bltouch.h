#pragma once
// BLTouch driver (step 6.5). Controls servo via hal_servo.h non-blocking (no long loop).
// Probe signal arrives on Z-min input. In this step only its raw level is displayed.
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// BLTouch commands. Order must match kCmds table in bltouch.cpp.
enum class BltouchCmd : uint8_t {
    Deploy       = 0,   // Deploy pin (angle 10)
    Stow         = 1,   // Stow pin (angle 90)
    SelfTest     = 2,   // Probe self-test (angle 120)
    AlarmRelease = 3    // Alarm release (angle 160)
};

// Pin state after last completed command.
enum class BltouchPin : uint8_t {
    Unknown  = 0,   // Unknown (after power-on, during command, after SelfTest or AlarmRelease)
    Deployed = 1,   // Deployed
    Stowed   = 2    // Stowed
};

constexpr uint32_t kBltouchPeriodMs         = 10U;     // Scheduler task period
constexpr uint32_t kBltouchHoldMs           = MC_BLTOUCH_HOLD_MS;    // Pulse transmission duration for each command
constexpr uint32_t kBltouchSettleMs         = MC_BLTOUCH_SETTLE_MS;  // Settle time after Deploy and Stow
constexpr uint32_t kBltouchSelfTestSettleMs = MC_BLTOUCH_SELFTEST_MS; // Settle time after SelfTest
constexpr uint32_t kBltouchAlarmSettleMs    = MC_BLTOUCH_ALARM_MS;   // Settle time after AlarmRelease

// Called once at initialization. Does not touch hardware.
void mc_bltouch_init();
// Scheduler task (every kBltouchPeriodMs): advances pulse and settle phases and updates debug variables.
void mc_bltouch_poll();

// Starts command. Returns false = refused (busy, killed state, invalid command, or servo error) and increments refusal counter.
bool mc_bltouch_start(BltouchCmd cmd);
// Is a command (pulse or settle) currently in progress?
bool mc_bltouch_busy();
// Pin state after last completed command.
BltouchPin mc_bltouch_pin_state();
// Raw level of probe signal pin (HIGH = true). Same as raw Z-min read and not inverted.
bool mc_bltouch_probe_raw();
// Converts angle (10, 90, 120, or 160) to command. Returns false = angle not allowed and out is unchanged.
bool mc_bltouch_cmd_from_angle(uint32_t angle, BltouchCmd& out);
// A G-code command was refused (invalid parameter); increments refusal counter only.
void mc_bltouch_note_refused();

}  // namespace mc
