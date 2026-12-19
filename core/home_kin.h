#pragma once
// Homing configuration and kinematics pose model for non-Cartesian mechanisms (step 15.7-B-1).
// Defines homing mode, home Cartesian and motor poses, switch directions, search limits,
// backoff distances, and feedrates per mechanism type. No ST headers included.
#include <stdint.h>
#include "kinematics.h"

namespace mc {

enum class HomeMode : uint8_t {
    CartesianAxes = 0,   // Cartesian and Core family: each Cartesian axis homes independently
    Towers        = 1,   // Delta: all three towers home together
    Joints        = 2    // SCARA and Polar: joints home independently, Z uses Cartesian rule
};

// Returns homing mode for mechanism m.
HomeMode mc_hk_mode(Mechanism m);

// Cartesian pose of tool when all homed axes sit on their switches (mm).
// CartesianAxes: (0, 0, -probe Z offset)
// Towers: (0, 0, MC_DELTA_HEIGHT)
// Joints: forward kinematics of home motor pose for X and Y, -probe Z offset for Z.
// Returns false if mechanism is not implemented.
bool mc_hk_home_cart(Mechanism m, float cart[3]);

// Motor pose (mm-equivalent) when sitting on switches.
// CartesianAxes and Towers: inverse kinematics of mc_hk_home_cart().
// Joints: per-joint config macros for X and Y motor, -probe Z offset for Z motor.
bool mc_hk_home_motor(Mechanism m, float motor[3]);

// Direction (+1 or -1) in which motor moves TOWARD its switch in motor space.
// Towers: MC_DELTA_HOME_DIR for all three.
// Joints: config macros per joint. CartesianAxes: returns -1.
int8_t mc_hk_motor_dir(Mechanism m, uint8_t motor);

// Linear mechanisms only (Cartesian and Core): motor displacement (mm-eq) per +1 mm Cartesian axis cart_axis (0..2).
// Returns false for Delta, SCARA, and Polar.
bool mc_hk_axis_ratio(Mechanism m, uint8_t cart_axis, float ratio[3]);

// Maximum search travel (mm-eq) for switch before "endstop not found" error.
float mc_hk_search_max(Mechanism m, uint8_t pin);

// Back-off distance after fast hit (mm-eq).
float mc_hk_backoff(Mechanism m, uint8_t pin);

// Fast and slow stage feedrates (mm-eq per second).
float mc_hk_fast_feed(Mechanism m, uint8_t pin);
float mc_hk_slow_feed(Mechanism m, uint8_t pin);

// Initializes debug variables.
void mc_hk_init();

// Scheduler task (every 100 ms): refreshes read-only debug variables for active mechanism.
void mc_hk_poll();

}  // namespace mc
