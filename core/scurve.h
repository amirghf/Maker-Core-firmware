#pragma once
// ماژول S-curve (بند ۱۴.۲). هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

void mc_scurve_init();
bool mc_scurve_enabled_get();
void mc_scurve_enabled_set(bool enable);
void mc_scurve_poll();

}  // namespace mc
