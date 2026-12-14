#pragma once
// Input shaping module (step 14.4). No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

void     mc_shaper_init();
bool     mc_shaper_enabled_get();
void     mc_shaper_enabled_set(bool enable);
float    mc_shaper_freq_get(uint8_t axis); // 0 = X, 1 = Y
float    mc_shaper_zeta_get(uint8_t axis);
bool     mc_shaper_set(uint8_t axis, float freq_hz, float zeta);
uint32_t mc_shaper_delay_us(uint8_t axis);
uint32_t mc_shaper_a1_q16(uint8_t axis);
uint32_t mc_shaper_a2_q16(uint8_t axis);
void     mc_shaper_poll();

}  // namespace mc
