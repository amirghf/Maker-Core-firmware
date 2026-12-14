#pragma once
// Single or multi-axis movement with constant or trapezoidal speed (steps 5.3, 5.4, 5.5, and 5.7). No ST headers included here.
#include <stdint.h>
#include "hal_stepper.h"

namespace mc {

// Safety cap for each move (steps). Board is connected to machine and axis travel lengths are unknown, so kept small.
constexpr uint32_t kAxisMoveMaxSteps  = 2000U;
// Max rate cap for each move (steps per second).
constexpr uint32_t kAxisMoveMaxRateHz = 2000U;
// Allowed acceleration range for trapezoidal motion (steps per second squared) -- step 5.4
constexpr uint32_t kAxisAccelMinSps2 = 50U;
constexpr uint32_t kAxisAccelMaxSps2 = 20000U;

// Motion layer state
enum class MoveState : uint8_t {
    Idle    = 0,   // No move yet
    Moving  = 1,   // In motion
    Done    = 2,   // Move fully completed
    Aborted = 3,   // Move aborted mid-execution
    Refused = 4    // Last request refused
};

// Reason for last refused request
enum class MoveRefuse : uint8_t {
    None         = 0,
    Killed       = 1,   // Board is killed
    BadAxis      = 2,   // Invalid axis index
    ZeroSteps    = 3,   // Zero steps count
    TooManySteps = 4,   // Steps exceed kAxisMoveMaxSteps
    BadRate      = 5,   // Rate out of range
    Busy         = 6,   // Another move in progress
    NotArmed     = 7,   // mc_dbg_80_mv_arm is not 1 (test path only)
    StartFailed  = 8,   // Step generator failed to start
    BadAccel     = 9    // Acceleration out of range (step 5.4)
};

// Initializes state to zero. Called once at boot.
void mc_axis_move_init();
// Starts a constant speed move. Returns false if refused (reason recorded in debug variable).
bool mc_axis_move_start(StepAxis axis, bool forward, uint32_t steps, uint32_t rate_hz);
// Starts a trapezoidal move (step 5.4). Returns false if refused (reason recorded in debug variable).
bool mc_axis_move_start_ramp(StepAxis axis, bool forward, uint32_t steps,
                             uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2);
// Starts a multi-axis move (step 5.5). steps is a 4-element array of step counts (X, Y, Z, E), dir_mask is direction mask (bit 0 = X ... bit 3 = E; 1 = positive).
// Rate and acceleration apply to primary axis (max steps). Returns false if refused (reason recorded in debug variable).
bool mc_axis_move_start_multi(const uint32_t* steps, uint8_t dir_mask,
                              uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2);
// Starts chained execution of blocks in planner queue (step 5.7). Step generator executes blocks back-to-back without stopping.
// State remains Moving until last block completes (or aborts). Returns false if refused (reason recorded in debug variable).
bool mc_axis_move_start_plan();
// Aborts current move (no effect if no move in progress).
void mc_axis_move_abort();
// Is a move currently in progress?
bool mc_axis_move_busy();
// Axis position in steps (since power-on). Invalid axis = 0.
int32_t mc_axis_position_steps(StepAxis axis);
// Current state.
MoveState mc_axis_move_state();
// Scheduler task (every 10 ms): detects move completion, handles test path with debug variables, and updates them.
void mc_axis_move_poll();

}  // namespace mc
