#pragma once
// ماژول Linear Advance (بند ۱۴.۱). هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

void     mc_la_init();
float    mc_la_k_get();
bool     mc_la_k_set(float k);
bool     mc_la_enabled_get();
void     mc_la_enabled_set(bool enable);
uint32_t mc_la_extra_emitted();
void     mc_la_note_extra_emitted(int32_t count);
void     mc_la_poll();

}  // namespace mc

