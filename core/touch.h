#pragma once
// Convert raw touch coordinates to pixel coordinates (three-point calibration). No ST headers included.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Debug variable for touch calibration coefficients (step 8.15)
extern volatile float mc_dbg_375_touch_coef[6];

#ifdef __cplusplus
}

namespace mc {

// Calculates calibration coefficients using three points (raw touch coords and corresponding pixel coords).
// false = points are collinear or too close, calculation impossible.
bool mc_touch_calibrate_3pt(const uint16_t raw_x[3], const uint16_t raw_y[3],
                            const uint16_t scr_x[3], const uint16_t scr_y[3]);
// Returns true if touch has been calibrated.
bool mc_touch_is_calibrated();
// Converts raw coordinates to pixel coordinates (clamped to screen bounds). false = not calibrated.
bool mc_touch_apply(uint16_t raw_x, uint16_t raw_y, uint16_t* scr_x, uint16_t* scr_y);

// Get touch calibration coefficients (6 float array). false = not calibrated (step 8.15)
bool mc_touch_get_coef(float out[6]);
// Set touch calibration coefficients (6 float array). true = success, false = invalid (step 8.15)
bool mc_touch_set_coef(const float in[6]);

}  // namespace mc
#endif

