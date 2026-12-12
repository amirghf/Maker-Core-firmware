#pragma once
// صفحه خطای قابل ادامه گرمایش (بند ۱۳.۴). هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>

namespace mc {

enum class HrecUiResult : uint8_t {
    Stay = 0,
    Done = 1
};

void mc_ui_hrec_open();
HrecUiResult mc_ui_hrec_poll();

}  // namespace mc
