#pragma once
// S-curve module (step 14.2). No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

void mc_scurve_init();
bool mc_scurve_enabled_get();
void mc_scurve_enabled_set(bool enable);
void mc_scurve_poll();

}  // namespace mc
