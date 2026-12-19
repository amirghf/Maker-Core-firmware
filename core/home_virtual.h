#pragma once
// Dual-mode homing layer and virtual limit switch model (step 15.7-B-3).
// Models carriage distance to limit switches in virtual test mode, and executes
// virtual homing stages without motor step generation. No ST headers included.
#include <stdint.h>
#include "kinematics.h"

namespace mc {

// Initializes virtual homing model state.
void mc_hv_init();

// Scheduler task (every 100 ms): handles hv_apply request and updates debug variables.
void mc_hv_poll();

// Returns true if virtual test mode is currently active (same as mc_kin_virtual_get()).
bool mc_hv_active();

// Virtual counterpart of mc_endstop_triggered(pin).
bool mc_hv_endstop(uint8_t pin);

// Applies a motor-space displacement (mm-equivalent) to the virtual carriages.
// Updates dist_um based on mechanism geometry.
void mc_hv_apply_motor_delta(const float dmotor[3]);

// Starts a virtual homing stage.
// ratio[3]: motor change (mm-eq) per 1 mm of stage travel, signed.
// watch: pins to watch (bit i = pin i).
void mc_hv_stage_begin(const float ratio[3], uint8_t watch, float total_mm, float feed_mm_s);

// Advances the virtual stage by elapsed real time (mc_millis). Stops at first watched switch.
void mc_hv_stage_poll();

// Is a virtual homing stage currently in progress?
bool mc_hv_stage_busy();

// Counter of stops caused by a watched switch (virtual counterpart of mc_stepgen_endstop_hits).
uint32_t mc_hv_hit_seq();

// Pins pressed at the last such stop (virtual counterpart of mc_stepgen_endstop_last_mask).
uint8_t mc_hv_hit_mask();

// Distance traveled (micrometers of stage distance) during the current or last stage.
uint32_t mc_hv_travelled_um();

// Aborts the current virtual stage.
void mc_hv_stage_abort();

}  // namespace mc
