// Implementation of motion block queue (step 5.6 and 5.7). From step 5.7 blocks are held in planner.cpp and executed without stopping.
// No ST header is included here.
#include "motion_queue.h"
#include "planner.h"
#include "step_gen.h"
#include "stepper_out.h"
#include "axis_move.h"
#include "hal_step_timer.h"
#include "error.h"
#include "extruder.h"
#include "alert.h"

// Step 5.6 debug variables (numbers are permanent)
extern "C" {
volatile uint32_t mc_dbg_111_mq_push     = 0;  // For testing: read-write. Setting 1 builds a block from mc_dbg_100 to 104 and pushes to queue, then auto-clears.
volatile uint32_t mc_dbg_112_mq_run      = 0;  // For testing: read-write. When 1, queued blocks execute. When 0, blocks stay in queue.
volatile uint32_t mc_dbg_113_mq_clear    = 0;  // For testing: read-write. Setting 1 clears everything and aborts current execution, then auto-clears.
volatile uint32_t mc_dbg_114_mq_count    = 0;  // For testing: read-only. Count of waiting blocks in queue (excluding executing block).
volatile uint32_t mc_dbg_115_mq_pushed   = 0;  // For testing: read-only. Total accepted blocks count.
volatile uint32_t mc_dbg_116_mq_done     = 0;  // For testing: read-only. Count of blocks fully completed.
volatile uint32_t mc_dbg_117_mq_refused  = 0;  // For testing: read-only. Count of blocks refused at entry.
volatile uint32_t mc_dbg_118_mq_state    = 0;  // For testing: read-only. Queue state (0 Idle, 1 Waiting, 2 Running, 3 Cleared).
volatile uint32_t mc_dbg_119_mq_reason   = 0;  // For testing: read-only. Reason for last refusal (1 Full, 2 ZeroSteps, 3 TooManySteps, 4 BadRate, 5 Killed, 6 NotArmed).
}

// Debug variables of other files (defined in axis_move.cpp)
extern "C" {
extern volatile uint32_t mc_dbg_80_mv_arm;
extern volatile uint32_t mc_dbg_84_mv_rate_hz;
extern volatile uint32_t mc_dbg_92_ac_start_hz;
extern volatile uint32_t mc_dbg_93_ac_accel;
extern volatile uint32_t mc_dbg_100_mx_steps_x;
extern volatile uint32_t mc_dbg_101_mx_steps_y;
extern volatile uint32_t mc_dbg_102_mx_steps_z;
extern volatile uint32_t mc_dbg_103_mx_steps_e;
extern volatile uint32_t mc_dbg_104_mx_dirs;
}

namespace mc {

namespace {

bool g_started = false;   // Have we started a chained execution that has not finished?
bool g_cleared = false;   // Was queue cleared (for state 3)?

void note_refused(MqReason reason) {
    mc_dbg_117_mq_refused += 1U;
    mc_dbg_119_mq_reason = static_cast<uint32_t>(reason);
}

// Clears everything: if execution is in progress aborts it (step 5.7: executing block does not continue at junction speed)
void clear_all(bool mark) {
    const bool had = mc_axis_move_busy() || (mc_plan_count() != 0U);
    mc_axis_move_abort();
    mc_plan_clear();
    g_started = false;
    if (had && mark) {
        g_cleared = true;
    }
}

void update_debug() {
    mc_dbg_114_mq_count = mc_plan_count();
    mc_dbg_116_mq_done  = mc_stepgen_plan_done();
    if (mc_axis_move_busy()) {
        mc_dbg_118_mq_state = static_cast<uint32_t>(MqState::Running);
    } else if (mc_plan_count() != 0U) {
        mc_dbg_118_mq_state = (mc_dbg_112_mq_run == 1U)
                                  ? static_cast<uint32_t>(MqState::Running)
                                  : static_cast<uint32_t>(MqState::Waiting);
    } else if (g_cleared) {
        mc_dbg_118_mq_state = static_cast<uint32_t>(MqState::Cleared);
    } else {
        mc_dbg_118_mq_state = static_cast<uint32_t>(MqState::Idle);
    }
}

}  // namespace

void mc_mq_init() {
    mc_plan_init();
    g_started = false;
    g_cleared = false;
    mc_dbg_111_mq_push    = 0U;
    mc_dbg_112_mq_run     = 0U;
    mc_dbg_113_mq_clear   = 0U;
    mc_dbg_114_mq_count   = 0U;
    mc_dbg_115_mq_pushed  = 0U;
    mc_dbg_116_mq_done    = 0U;
    mc_dbg_117_mq_refused = 0U;
    mc_dbg_118_mq_state   = 0U;
    mc_dbg_119_mq_reason  = 0U;
}

bool mc_mq_push(const MotionBlock& block) {
    if (mc_is_killed()) {
        note_refused(MqReason::Killed);
        return false;
    }
    bool any_steps = false;
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (block.steps[i] != 0U) {
            any_steps = true;
        }
        if (block.steps[i] > kAxisMoveMaxSteps) {
            note_refused(MqReason::TooManySteps);
            return false;
        }
    }
    if (!any_steps) {
        note_refused(MqReason::ZeroSteps);
        return false;
    }
    if ((block.start_hz < kStepTimerMinHz) || (block.cruise_hz > kAxisMoveMaxRateHz) ||
        (block.start_hz > block.cruise_hz) ||
        (block.accel_sps2 < kAxisAccelMinSps2) || (block.accel_sps2 > kAxisAccelMaxSps2)) {
        note_refused(MqReason::BadRate);
        return false;
    }
    // Step 5.9: block with E steps is refused when extrusion prohibited (cold nozzle or invalid sensor). Checked before enabling drivers.
    if ((block.steps[3] != 0U) && !mc_extruder_allowed()) {
        note_refused(MqReason::ColdExtrude);
        mc_extruder_note_refused();
        mc_alert_cold_extrude_trigger();
        return false;
    }
    if (mc_plan_count() >= (kPlanQueueSize - 1U)) {
        note_refused(MqReason::Full);
        return false;
    }
    // Step 5.7: block axis drivers enabled here so interrupt does not encounter disabled driver when switching blocks
    for (uint8_t i = 0U; i < 4U; ++i) {
        if ((block.steps[i] != 0U) && !mc_motor_enable(static_cast<StepAxis>(i), true)) {
            note_refused(MqReason::Killed);
            return false;
        }
    }
    if (!mc_plan_push(block)) {
        note_refused(MqReason::Full);
        return false;
    }
    g_cleared = false;
    mc_dbg_115_mq_pushed += 1U;
    return true;
}

void mc_mq_clear() {
    clear_all(true);
}

uint16_t mc_mq_count() {
    return mc_plan_count();
}

bool mc_mq_busy() {
    return mc_axis_move_busy() || (mc_plan_count() != 0U);
}

void mc_mq_poll() {
    // 1) Queue clear request
    if (mc_dbg_113_mq_clear == 1U) {
        mc_dbg_113_mq_clear = 0U;
        mc_mq_clear();
    }

    // 2) kill or arm != 1: clear all, refuse push request
    if (mc_is_killed() || (mc_dbg_80_mv_arm != 1U)) {
        if (mc_dbg_111_mq_push == 1U) {
            mc_dbg_111_mq_push = 0U;
            note_refused(mc_is_killed() ? MqReason::Killed : MqReason::NotArmed);
        }
        clear_all(true);
        mc_dbg_112_mq_run = 0U;
        update_debug();
        return;
    }

    // 3) Push block request from debug variables
    if (mc_dbg_111_mq_push == 1U) {
        mc_dbg_111_mq_push = 0U;
        MotionBlock b;
        b.steps[0]    = mc_dbg_100_mx_steps_x;
        b.steps[1]    = mc_dbg_101_mx_steps_y;
        b.steps[2]    = mc_dbg_102_mx_steps_z;
        b.steps[3]    = mc_dbg_103_mx_steps_e;
        b.dir_mask    = static_cast<uint8_t>(mc_dbg_104_mx_dirs & 0x0FU);
        b.start_hz    = mc_dbg_92_ac_start_hz;
        b.cruise_hz   = mc_dbg_84_mv_rate_hz;
        b.accel_sps2  = mc_dbg_93_ac_accel;
        mc_mq_push(b);
    }

    // 4) Chained execution started by us: check completion or abort
    if (g_started) {
        const MoveState st = mc_axis_move_state();
        if (st == MoveState::Moving) {
            update_debug();
            return;
        }
        g_started = false;
        if (st != MoveState::Done) {
            // Aborted or refused: remainder of queue is invalid
            clear_all(true);
            g_cleared = true;
            mc_dbg_112_mq_run = 0U;
            update_debug();
            return;
        }
    }

    // 5) Start execution (only if allowed, block in queue, and motion layer is idle)
    if ((mc_dbg_112_mq_run == 1U) && (mc_plan_count() != 0U) && !mc_axis_move_busy()) {
        if (mc_axis_move_start_plan()) {
            g_started = true;
        } else {
            clear_all(true);
            g_cleared = true;
            mc_dbg_112_mq_run = 0U;
        }
    }

    update_debug();
}

}  // namespace mc
