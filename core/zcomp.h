#pragma once
// ماژول مشترک جبران Z (بند ۱۴.۳ و ۱۴.۵). هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// راه‌اندازی ماژول
void mc_zcomp_init();

// جبران هدف برای موقعیت نازل (x, y) و Z منطقی را برحسب میلی‌متر حساب می‌کند
float mc_zcomp_target(float x_nozzle, float y_nozzle, float z_logical);

// آخرین جبرانی که واقعاً روی موتور اعمال شده را برحسب میلی‌متر برمی‌گرداند
float mc_zcomp_applied();

// بعد از اتمام موفق یا جزیی حرکت، جبران اعمال‌شده را ثبت می‌کند
void mc_zcomp_commit(float comp_val);

// قبل از مسیرهای غیر G0/G1: موقعیت منطقی را Z + comp_applied می‌کند و comp_applied را صفر می‌کند
void mc_zcomp_release();

// بیبی‌استپ (بند ۱۴.۵)
float mc_zcomp_baby_get();
bool  mc_zcomp_baby_add(float delta_mm);
void  mc_zcomp_baby_reset();
bool  mc_zcomp_baby_commit_to_probe();
int32_t mc_zcomp_baby_pending_steps();
void  mc_zcomp_baby_consume_steps(int32_t steps);

}  // namespace mc
