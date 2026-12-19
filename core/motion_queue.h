#pragma once
// Motion block queue (step 5.6 and 5.7). No ST header is included here.
// From step 5.7 blocks are stored in planner and step generator executes them continuously.
#include <stdint.h>

namespace mc {

// Motion block flag bit fields
constexpr uint8_t kMotionBlockFlagLA            = 0x01U;   // Bit 0: Linear Advance
constexpr uint8_t kMotionBlockFlagSCurve        = 0x02U;   // Bit 1: S-curve acceleration
constexpr uint8_t kMotionBlockFlagShaper        = 0x04U;   // Bit 2: Input shaping
constexpr uint8_t kMotionBlockFlagWatchOverride = 0x08U;   // Bit 3: Explicit watch_mask overrides make_neg_mask

// Motion block: multi-axis trapezoidal move (same inputs as mc_axis_move_start_multi)
struct MotionBlock {
    uint32_t steps[4];     // Steps for each axis: X, Y, Z, E
    uint32_t start_hz;     // Start and end rate (steps/s)
    uint32_t cruise_hz;    // Cruise rate (steps/s)
    uint32_t accel_sps2;   // Acceleration (steps/s²)
    uint8_t  dir_mask;     // bit 0 = X ... bit 3 = E; 1 = positive
    uint8_t  flags;        // bit 0 = LA, bit 1 = S-curve, bit 2 = Shaper, bit 3 = WATCH_OVERRIDE (default 0)
    uint8_t  watch_mask;   // Explicit endstop watch mask when WATCH_OVERRIDE is set (bit 0=X, 1=Y, 2=Z)
};

// Reason for last input block refusal
enum class MqReason : uint8_t {
    None         = 0,
    Full         = 1,   // Queue is full (15 blocks, kPlanQueueSize in planner.h)
    ZeroSteps    = 2,   // All axes steps are zero
    TooManySteps = 3,   // Axis steps exceed kAxisMoveMaxSteps
    BadRate      = 4,   // Start rate, cruise rate, or acceleration out of range
    Killed       = 5,   // Board killed
    NotArmed     = 6,   // mc_dbg_80_mv_arm != 1 (test path only)
    ColdExtrude  = 7     // Cold extrusion or extruder temp sensor invalid (step 5.9)
};

// Queue state
enum class MqState : uint8_t {
    Idle    = 0,   // Queue empty and no block executing
    Waiting = 1,   // Block in queue but execution not allowed (mc_dbg_112_mq_run != 1)
    Running = 2,   // A block is moving or queue is running
    Cleared = 3    // Queue cleared due to abort, kill, arm, failed start, or clear command (remains until next push)
};

// Clears everything to zero. Call once at startup.
void mc_mq_init();
// Pushes a validated block to queue. false if refused (reason in debug variable).
bool mc_mq_push(const MotionBlock& block);
// Clears everything: waiting blocks and (step 5.7) aborts current execution.
void mc_mq_clear();
// Count of waiting blocks in queue (excluding executing block).
uint16_t mc_mq_count();
// Is a block in queue or currently executing?
bool mc_mq_busy();
// Scheduler task (every 10 ms): executes blocks, test path with debug variables, and updates.
void mc_mq_poll();

}  // namespace mc
