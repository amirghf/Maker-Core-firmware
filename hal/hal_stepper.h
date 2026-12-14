#pragma once
// Board-independent stepper output interface (step 5.1). No ST headers included here.
#include <stdint.h>

namespace mc {

enum class StepAxis : uint8_t {
    X = 0,
    Y = 1,
    Z = 2,
    E = 3,
    Count = 4   // Always last; axis count
};

// Enables or disables driver. on = true means motor is locked (A4988: EN pin LOW).
// Invalid index is ignored.
void mc_stepper_enable(StepAxis axis, bool on);
// Is driver currently enabled? (Read from actual EN pin level). Invalid index = false.
bool mc_stepper_is_enabled(StepAxis axis);
// Logical direction: forward = true means positive direction. Hardware inversion is inside board implementation.
void mc_stepper_set_dir(StepAxis axis, bool forward);
// Current logical direction (from actual DIR pin level and inversion). Invalid index = false.
bool mc_stepper_get_dir(StepAxis axis);
// Outputs a STEP pulse: pin HIGH, wait at least 2us, pin LOW, wait at least 2us.
// Outputs pulse even if driver is disabled; prevention is handled by higher layer.
void mc_stepper_pulse(StepAxis axis);
// Actual physical level of STEP pin (for testing; should be false in idle state).
bool mc_stepper_step_level(StepAxis axis);

}  // namespace mc
