#pragma once
// Core stepper outputs (step 5.1). No ST headers included here.
#include "hal_stepper.h"

namespace mc {

// Disables all drivers. Called once during startup.
void mc_stepper_out_init();
// Enables/disables a driver. Returns false and does nothing if board killed or axis invalid.
bool mc_motor_enable(StepAxis axis, bool on);
// Disables all drivers.
void mc_motor_disable_all();
// Scheduler task (every 10 ms): Tests via debug variables and updates them.
void mc_stepper_out_poll();

}  // namespace mc
