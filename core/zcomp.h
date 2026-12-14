#pragma once
// Shared Z compensation module (steps 14.3 & 14.5). No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// Module initialization
void mc_zcomp_init();

// Calculates target compensation for nozzle position (x, y) and logical Z in millimeters
float mc_zcomp_target(float x_nozzle, float y_nozzle, float z_logical);

// Returns last compensation actually applied to motor in millimeters
float mc_zcomp_applied();

// Records applied compensation after successful or partial move completion
void mc_zcomp_commit(float comp_val);

// Before non G0/G1 moves: sets logical position to Z + comp_applied and resets comp_applied to zero
void mc_zcomp_release();

// Babystep (step 14.5)
float mc_zcomp_baby_get();
bool  mc_zcomp_baby_add(float delta_mm);
void  mc_zcomp_baby_reset();
bool  mc_zcomp_baby_commit_to_probe();
int32_t mc_zcomp_baby_pending_steps();
void  mc_zcomp_baby_consume_steps(int32_t steps);

}  // namespace mc
