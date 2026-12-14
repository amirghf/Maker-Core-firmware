#pragma once
// Rotary encoder driver and button (step 8.8).
// Uses hal headers only. No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// Initialize encoder module
void mc_encoder_init();

// Scheduler task (every 1 ms): quadrature decoding, button debouncing, and beep generation
void mc_encoder_poll();

// Retrieve accumulated rotation clicks since last call (signed, negative or positive) and clear buffer
int32_t mc_encoder_take_clicks();

// Has button been pressed since last call? (one-time consume, clears flag)
bool mc_encoder_take_press();

// Is button currently down (pressed)?
bool mc_encoder_is_pressed();

// Encoder activity counter: increments with each rotation click and button press (not consumed, does not clear buffer) (step 8.19)
uint32_t mc_encoder_activity_count();

}  // namespace mc
