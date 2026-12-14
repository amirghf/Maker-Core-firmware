#pragma once
// Probing with BLTouch probe (step 6.6): G30 command and probe offset (M851). No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"
#include "gcode_handlers.h"

#ifdef __cplusplus
extern "C" {
#endif

// Probe safe point debug variables (step 10.9, defined in probe.cpp)
extern volatile uint32_t mc_dbg_478_psafe_refused_cnt; // Read-only: count of G28 Z or G30 refused due to unsafe probe point
extern volatile int32_t  mc_dbg_479_psafe_last_x_um;   // Read-only: probe X point at last refusal (micrometers)
extern volatile int32_t  mc_dbg_480_psafe_last_y_um;   // Read-only: probe Y point at last refusal (micrometers)

#ifdef __cplusplus
}
#endif

namespace mc {

constexpr float kProbeMaxMm          = MC_PROBE_MAX_MM;       // Z downward search distance cap (mm)
constexpr float kProbeApproachMmS    = MC_PROBE_APPROACH_MM_S;  // Downward approach feedrate (mm/s)
constexpr float kProbeReturnMmS      = MC_PROBE_RETURN_MM_S;    // Return feedrate to start height (mm/s)
constexpr float kProbeOffsetXYMaxMm  = MC_PROBE_OFFSET_XY_LIMIT_MM; // Max magnitude of X and Y offset
constexpr float kProbeOffsetZMaxMm   = MC_PROBE_OFFSET_Z_LIMIT_MM;  // Max magnitude of Z offset

// Call once at startup. Does not touch hardware.
void mc_probe_init();
// Scheduler task (every 100 ms): updates debug variables.
void mc_probe_poll();

// Set Z downward search cap for G30 (mm, 0 = no extra cap)
void mc_probe_cap_set_mm(float mm);

// Get z_bed of last successful G30 (mm). true only if last G30 succeeded.
bool mc_probe_last_bed_z_get(float& z_bed_mm);

// Execute G30. Returns Busy until finished and does not block.
GcodeStatus mc_probe_run(const GcodeCommand& cmd, bool first_call);
// Is G30 currently running?
bool mc_probe_busy();

// Probe offset (0 = X, 1 = Y, 2 = Z) in mm. Bad axis -> 0.
float mc_probe_offset_get(uint8_t axis);
// Is value valid for axis? (bad axis, NaN, or out of limits -> false)
bool mc_probe_offset_valid(uint8_t axis, float mm);
// Sets value. false = invalid and nothing changes.
bool mc_probe_offset_set(uint8_t axis, float mm);
// Command refused (invalid parameter); increments counter only.
void mc_probe_note_refused();

// Check if probe point (nozzle position + offset) is inside safe bed area (step 10.9)
bool mc_probe_point_ok(float x_nozzle, float y_nozzle);
// Record refusal due to unsafe probe point (step 10.9)
void mc_probe_note_unsafe_refused(float x_probe, float y_probe);

}  // namespace mc
