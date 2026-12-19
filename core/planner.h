#pragma once
// Motion planner (step 5.7): trapezoidal profile for each block, junction speed (junction deviation)
// and lookahead. No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"
#include "motion_queue.h"

namespace mc {

// Planner queue size (power of 2). Actual capacity is 15 blocks.
constexpr uint8_t kPlanQueueSize = 16U;
// Default junction deviation (micrometers)
constexpr uint32_t kPlanDefaultJunctionUm = MC_JUNCTION_DEVIATION_UM;
constexpr uint32_t kPlanMinJunctionUm     = 1U;
constexpr uint32_t kPlanMaxJunctionUm     = 5000U;

// What ISR needs to execute a block (integer only).
struct PlanExec {
    uint32_t steps[4];     // Steps per axis
    uint8_t  dir_mask;     // bit 0 = X ... bit 3 = E; 1 = positive
    uint8_t  master;       // Master axis index
    uint32_t total;        // Master axis total steps
    uint32_t entry_sq;     // Entry rate square (steps/s, for master axis of this block)
    uint32_t exit_sq;      // Exit rate square
    uint32_t nominal_hz;   // Cruise rate
    uint32_t accel;        // Acceleration (steps/s²)
    uint32_t n_acc;        // Acceleration phase step count
    uint32_t n_dec;        // Deceleration phase step count
    uint8_t  flags;        // Flags: bit 0 = LA, bit 1 = S-curve, bit 2 = Shaper, bit 3 = WATCH_OVERRIDE
    uint8_t  watch_mask;   // Explicit endstop watch mask when WATCH_OVERRIDE is set (bit 0=X, 1=Y, 2=Z)
};

// Clears everything to zero. Call once at startup.
void mc_plan_init();
// Pushes a block (input 5.6) to queue, calculates entry and exit speeds, and runs lookahead.
// false if queue is full. Rate and step validation handled by caller (motion_queue).
bool mc_plan_push(const MotionBlock& block);
// Clears all waiting blocks. Call only when step generator is stopped.
void mc_plan_clear();
// Count of waiting blocks (excluding executing block).
uint16_t mc_plan_count();
// Step generator ISR only: fetches first waiting block. false if queue is empty.
bool mc_plan_isr_take(PlanExec& out);
// Scheduler task (every 10 ms): re-plans if necessary and updates debug variables.
void mc_plan_poll();
// Set and get junction deviation in micrometers (step 5.11)
bool mc_plan_jd_set(uint32_t um);
uint32_t mc_plan_jd_get();

}  // namespace mc
