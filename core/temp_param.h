#pragma once
// Temperature parameter conversion (degrees float to integer x10) with rounding and clamping (step 4.8).
// No ST headers included here.
#include <stdint.h>

namespace mc {

inline int32_t mc_temp_c_to_x10(float c) {
    if (!(c == c)) { return 0; }          // NaN
    if (c > 1000.0f)  { c = 1000.0f; }
    if (c < -100.0f)  { c = -100.0f; }
    float v = c * 10.0f;
    v = (v >= 0.0f) ? (v + 0.5f) : (v - 0.5f);
    return static_cast<int32_t>(v);
}

}  // namespace mc
