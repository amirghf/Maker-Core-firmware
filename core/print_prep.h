#pragma once
// Checks and initial settings before SD/OTG print (step 13.5). No ST header is included here.
#include "print_ctrl.h"

namespace mc {

PctlResult mc_prep_check();
void mc_prep_apply();

}  // namespace mc
