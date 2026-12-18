#pragma once
// Soft limits (step 5.10): Minimum and maximum position of each X, Y, and Z axis in millimeters.
// Axis E has no limits. This module only stores values and checks bounds; does not touch hardware.
// Step 5.11 (G0 and G1) uses mc_softlimit_allows and mc_softlimit_allows_all.
// No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Homed soft limits debug variables (step 10.6, defined in soft_limits.cpp)
extern volatile uint32_t mc_dbg_473_hsl_refused_cnt; // Read-only: Number of moves rejected due to out-of-bounds after homing
extern volatile uint32_t mc_dbg_474_hsl_last_axis;    // Read-only: Axis of last rejection: 0=X, 1=Y, 2=Z, 3=G92

#ifdef __cplusplus
}
#endif

namespace mc {

// Default values (usable motion travel size; refined after homing in phase 6)
constexpr float kSoftLimitDefaultMinMm  = MC_SOFT_MIN_MM;
constexpr float kSoftLimitDefaultMaxXMm = MC_SOFT_MAX_X_MM;
constexpr float kSoftLimitDefaultMaxYMm = MC_SOFT_MAX_Y_MM;
constexpr float kSoftLimitDefaultMaxZMm = MC_SOFT_MAX_Z_MM;

// Called once during startup.
void mc_softlimit_init();
// Scheduler task (every 100 ms): Executes debug variable requests and updates variables.
void mc_softlimit_poll();

// Enable/disable switch for all limits (default: enabled).
bool mc_softlimit_enabled_get();
void mc_softlimit_enabled_set(bool enabled);

// Minimum and maximum of an axis (0 = X, 1 = Y, 2 = Z). Invalid index -> 0.
float mc_softlimit_min_get(uint8_t axis);
float mc_softlimit_max_get(uint8_t axis);
// false if axis index is invalid (0 to 2 only), value is NaN or outside +-kModeMaxPositionMm,
// or min is greater than or equal to max; nothing is changed in that case.
bool mc_softlimit_set(uint8_t axis, float min_mm, float max_mm);

// Helper: is axis active (homed, or virtual mode with force flag)? (step 15.7 part A)
bool is_axis_active(uint8_t axis);

// Is this target allowed for this axis?
// true if limits disabled, or axis E (or non 0..2 index), or min <= target <= max.
// false if limits enabled and target is out of bounds or NaN.
bool mc_softlimit_allows(uint8_t axis, float target_mm);
// Takes target for all four axes (X, Y, Z, E). true only if X, Y, and Z are all allowed.
bool mc_softlimit_allows_all(const float target_mm[4]);
// Check Cartesian point (X, Y, Z mm) against active mechanism limits/shape (step 15.7 part A)
bool mc_softlimit_allows_point(const float cart[3]);

// Debug counter: Count every refusal (both invalid write and disallowed target).
void mc_softlimit_note_refused();
// step 10.6: Log refusal due to out-of-bounds after homing (axis 0=X, 1=Y, 2=Z, 3=G92)
void mc_softlimit_note_homed_refused(uint8_t axis);

}  // namespace mc
