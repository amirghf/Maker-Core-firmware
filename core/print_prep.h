#pragma once
// بررسی و تنظیمات اولیه قبل از چاپ از SD/OTG (بند ۱۳.۵). هیچ هدر ST اینجا include نمی‌شود.
#include "print_ctrl.h"

namespace mc {

PctlResult mc_prep_check();
void mc_prep_apply();

}  // namespace mc
