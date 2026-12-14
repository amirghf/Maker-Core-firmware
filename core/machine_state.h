#pragma once
// Machine state read by commands: axes position and "is motion busy".
// Step 5.12: mc_motion_busy connected to real motion.
// No ST header is included here.
#include <stdint.h>

namespace mc {

constexpr uint8_t kAxisX = 0;
constexpr uint8_t kAxisY = 1;
constexpr uint8_t kAxisZ = 2;
constexpr uint8_t kAxisE = 3;
constexpr uint8_t kAxisCount = 4;

// Current position of an axis in mm (out of range axis number -> 0).
float mc_position_get(uint8_t axis);
// Sets position of an axis (out of range axis number is ignored).
void mc_position_set(uint8_t axis, float mm);

// Is motion in progress or queued? true if motion block is queued or executing (mc_mq_busy) or test variable mc_dbg_185_motion_fake_busy is set.
bool mc_motion_busy();

}  // namespace mc
