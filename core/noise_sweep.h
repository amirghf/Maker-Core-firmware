#pragma once
// Noise source sweep tool for acoustic measurement (step 16.1). No ST header included.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Debug variables for noise sweep (step 16.1)
extern volatile uint32_t mc_dbg_700_ns_axis_req;        // Writable: 1=X, 2=Y, 3=Z (self-clears to 0)
extern volatile uint32_t mc_dbg_701_ns_mode;            // Writable: 1 = constant feedrate sweep, 2 = accel sweep
extern volatile uint32_t mc_dbg_702_ns_run_next;        // Writable: 1 = run next pass (self-clears to 0)
extern volatile uint32_t mc_dbg_703_ns_pass_idx;        // Read-only: current or last pass index (255 = none)
extern volatile uint32_t mc_dbg_704_ns_pass_value;      // Read-only: pass value (Hz in mode 1, sps^2 in mode 2)
extern volatile int32_t  mc_dbg_705_ns_pass_mmps_x1000; // Read-only: pass speed in mm/s * 1000 (mode 1 only)
extern volatile uint32_t mc_dbg_706_ns_state;           // Read-only: 0 idle, 1 ready, 2 running, 3 done, 4 error
extern volatile uint32_t mc_dbg_707_ns_total;           // Read-only: total passes count
extern volatile uint32_t mc_dbg_708_ns_reason;          // Read-only: refusal/failure reason (0 none, 1 arm, 2 killed, 3 busy, 4 bad param, 5 start failed, 6 aborted mid-motion)

#ifdef __cplusplus
}

namespace mc {

void mc_noise_init();
void mc_noise_poll();

}  // namespace mc
#endif
