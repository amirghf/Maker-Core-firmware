#pragma once
// Noise source identification tool (step 16.1). Performs constant speed or acceleration sweeps on X, Y, or Z.
// No ST headers are included here.
#include <stdint.h>

namespace mc {

void mc_noise_init();
void mc_noise_poll();

}  // namespace mc
