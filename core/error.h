#pragma once
// Error and kill system. No ST headers are included here.
#include <stdint.h>

namespace mc {

// Error codes. New codes are appended at the end in future steps; do not change previous numbers.
enum class ErrorCode : uint8_t {
    None           = 0,
    Test           = 1,   // Test error for testing kill
    SelfTestFailed = 2,   // A self-test failed during boot
    Internal       = 3,   // Internal firmware error
    MinTempExtruder = 4,   // Extruder temp below min, sensor disconnected/shorted, or invalid ADC (steps 4.6 and 4.10)
    MaxTempExtruder = 5,   // Extruder temp above max (step 4.6)
    MinTempBed      = 6,   // Bed temp below min, sensor disconnected/shorted, or invalid ADC (steps 4.6 and 4.10)
    MaxTempBed       = 7,    // Bed temp above max (step 4.6)
    WatchHeatingEx   = 8,    // Extruder: temp did not rise in watch window (step 4.7)
    WatchHeatingBed  = 9,    // Bed: temp did not rise in watch window (step 4.7)
    ThermalRunawayEx = 10,   // Extruder: thermal runaway after reaching target (step 4.7)
    ThermalRunawayBed = 11,  // Bed: thermal runaway after reaching target (step 4.7)
    HeaterFailedEx   = 12,   // Extruder: failed to reach target within timeout (step 4.7)
    HeaterFailedBed  = 13,   // Bed: failed to reach target within timeout (step 4.7)
    EndstopDuringPrint = 14, // Endstop triggered during print (step 10.8)
    EmergencyStop      = 15  // Emergency stop M112 (step 10.14)
};

// Halts the board: sets all outputs to safe state and remains in safe loop until manual reset.
// Never returns. In loop, watchdog is fed and error message is announced via buzzer and USB.
[[noreturn]] void mc_kill(ErrorCode code);

// Is board in killed state? (for code called from ISR)
bool mc_is_killed();

// Last error code (None if no error).
ErrorCode mc_last_error();

}  // namespace mc
