#pragma once
// Mechanism-independent kinematics layer and virtual test mode (steps 15.1 and 15.2).
// Converts Cartesian position (X, Y, Z in mm) to motor position (A, B, C in mm-equivalent = motor steps / steps per mm) and back.
// Axis E is not part of kinematics. No ST header is included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

enum class Mechanism : uint8_t {
    Cartesian = 0,
    CoreXY    = 1,
    CoreXZ    = 2,
    CoreYZ    = 3,
    Delta     = 4,
    Scara     = 5,
    Polar     = 6,
    CoreXYInv = 7,
    CoreXZInv = 8,
    CoreYZInv = 9
};

// Number of mechanism ids
constexpr uint8_t kMechCount = 10U;

// Is the math of this mechanism available? (Cartesian, Core family (ids 0 to 3 and 7 to 9), Delta (id 4), SCARA (id 5), Polar (id 6))
bool mc_kin_implemented(Mechanism m);
// Is the motor-to-Cartesian map of this mechanism linear? (Cartesian and Core: true. Delta, SCARA, Polar: false.)
// A non-linear mechanism needs every G0/G1 split into short segments.
bool mc_kin_is_linear(Mechanism m);
// Mechanism in use now: the test selection while virtual mode is on (if a valid one is set), otherwise MC_KINEMATICS.
Mechanism mc_kin_active();
// Cartesian (X, Y, Z mm) to motor (A, B, C mm-equivalent). false if the mechanism is not implemented or a value is NaN or infinite.
bool mc_kin_inverse(Mechanism m, const float cart[3], float motor[3]);
// Motor (A, B, C mm-equivalent) to Cartesian (X, Y, Z mm). Same refusal rules.
bool mc_kin_forward(Mechanism m, const float motor[3], float cart[3]);
// Is the Cartesian (X, Y) position within the printable/usable workspace of mechanism m? (step 15.7 part A)
bool mc_kin_area_allows_xy(Mechanism m, float x, float y);
// Is virtual mode on? (no real motion, drivers forced off)
bool mc_kin_virtual_get();
// Virtual mode accounting: called by G0/G1 instead of pushing a block to the motion queue.
// steps: 4 axis step counts (A, B, C, E); dir_mask: bit 0 = A ... bit 3 = E, 1 = positive.
void mc_kin_virtual_account(const uint32_t steps[4], uint8_t dir_mask);
// Called once at startup.
void mc_kin_init();
// Scheduler task (every 100 ms): handles debug variable requests and updates them.
void mc_kin_poll();

}  // namespace mc
