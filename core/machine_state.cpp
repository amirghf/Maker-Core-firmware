#include "machine_state.h"
#include "motion_queue.h"   // Step 5.12: for mc_mq_busy

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_185_motion_fake_busy = 0;   // Read-write (test): 1 means "motion in progress" (fake), 0 means fake off. Real motion is calculated separately (step 5.12)
}

namespace mc {
namespace {

float g_pos[kAxisCount] = { 0.0f, 0.0f, 0.0f, 0.0f };   // Axes position (mm)

}  // namespace

float mc_position_get(uint8_t axis) {
    if (axis >= kAxisCount) { return 0.0f; }
    return g_pos[axis];
}

void mc_position_set(uint8_t axis, float mm) {
    if (axis >= kAxisCount) { return; }
    g_pos[axis] = mm;
}

bool mc_motion_busy() {
    if (mc_dbg_185_motion_fake_busy != 0U) { return true; }   // Test path (fake)
    return mc_mq_busy();                                       // Step 5.12: real motion (block in queue or executing)
}

}  // namespace mc
