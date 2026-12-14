#pragma once
// Timer interrupt pulse generator for single or multiple axes (steps 5.2, 5.4, 5.5). No ST headers included here.
#include <stdint.h>
#include "hal_stepper.h"

namespace mc {

// Min and max trapezoidal acceleration (steps/s^2) - step 5.4
constexpr uint32_t kStepAccelMin = 50U;
constexpr uint32_t kStepAccelMax = 20000U;

// Starts an execution: sets direction and sends 'steps' pulses at rate_hz via timer interrupt.
// false (and no pulses) if: board killed, axis invalid, driver disabled,
// steps zero, rate out of HAL range, or another execution in progress.
bool mc_stepgen_start(StepAxis axis, bool forward, uint32_t steps, uint32_t rate_hz);
// Trapezoidal execution (step 5.4): rate ramps from start_hz at accel_sps2 to cruise_hz and ramps down at end.
// false (and no pulses) if: killed, axis invalid, driver disabled, steps zero, execution in progress,
// start_hz or cruise_hz out of HAL range, start_hz > cruise_hz, or accel outside kStepAccelMin to kStepAccelMax.
bool mc_stepgen_start_ramp(StepAxis axis, bool forward, uint32_t steps,
                           uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2);
// Multi-axis move (step 5.5): steps array of 4 axis step counts (X, Y, Z, E), dir_mask direction mask (bit 0 = X ... bit 3 = E; 1 = positive).
// Axis with maximum steps (lowest index on tie) is master axis; rate and accel computed for master, others stepped via Bresenham.
// false (and no pulses) if: killed, all steps zero, execution in progress, driver of an active axis disabled,
// start_hz or cruise_hz out of HAL range, start_hz > cruise_hz, or accel outside kStepAccelMin to kStepAccelMax.
bool mc_stepgen_start_multi(const uint32_t* steps, uint8_t dir_mask,
                            uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2);
// Number of pulses emitted for an axis in the last (or current) multi-axis move. Invalid axis = 0.
uint32_t mc_stepgen_axis_emitted(StepAxis axis);
// Chained execution from planner queue (step 5.7): takes first block from planner and starts execution.
// Subsequent blocks fetched by ISR without stopping timer. false (and no pulses) if: killed, execution in progress,
// queue empty, or driver of an axis in first block disabled (first block removed from queue; caller should clear queue).
bool mc_stepgen_plan_start();
// Is planner execution in progress? (for planner)
bool mc_stepgen_plan_active();
// Number of blocks fully completed since power-on.
uint32_t mc_stepgen_plan_done();
// Master axis step count of current (or last) block.
uint32_t mc_stepgen_block_total();
// Sum of signed steps taken for an axis in planner executions not yet added to axis_move position (including current block).
int32_t mc_stepgen_plan_delta(StepAxis axis);
// Returns that same sum and resets it to zero. Works only when execution is not in progress (otherwise returns 0).
int32_t mc_stepgen_plan_take_delta(StepAxis axis);
// Stops current execution (no-op if not running).
void mc_stepgen_stop();
// Changes rate during execution. false if not running or rate invalid.
bool mc_stepgen_set_rate(uint32_t rate_hz);
// Is execution in progress?
bool mc_stepgen_busy();
// Number of remaining steps.
uint32_t mc_stepgen_remaining();
// step 6.2: Number of times step generator was stopped due to endstop (since power-on).
uint32_t mc_stepgen_endstop_hits();
// step 6.2: Mask of axes whose endstops triggered during last endstop stop (bit 0 = X, 1 = Y, 2 = Z).
uint8_t mc_stepgen_endstop_last_mask();

// Registers interrupt hook and resets state. Called once during startup.
void mc_stepgen_init();
// Scheduler task (every 10 ms): Tests via debug variables and updates them.
void mc_stepgen_poll();

}  // namespace mc
