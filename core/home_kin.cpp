// Homing configuration and kinematics pose model for non-Cartesian mechanisms (step 15.7-B-1).
#include "home_kin.h"
#include "../config/mc_config.h"
#include "probe.h"
#include "motion_limits.h"
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_667_hk_mode        = 0U;  // Read-only: homing mode (0 CartesianAxes, 1 Towers, 2 Joints, 255 invalid)
volatile int32_t  mc_dbg_668_hk_home_x_um    = 0;   // Read-only: Cartesian home X (micrometers)
volatile int32_t  mc_dbg_669_hk_home_y_um    = 0;   // Read-only: Cartesian home Y (micrometers)
volatile int32_t  mc_dbg_670_hk_home_z_um    = 0;   // Read-only: Cartesian home Z (micrometers)
volatile int32_t  mc_dbg_671_hk_home_a_um    = 0;   // Read-only: Motor A home position (micrometers mm-equivalent)
volatile int32_t  mc_dbg_672_hk_home_b_um    = 0;   // Read-only: Motor B home position
volatile int32_t  mc_dbg_673_hk_home_c_um    = 0;   // Read-only: Motor C home position
volatile uint32_t mc_dbg_674_hk_dir_mask    = 0U;  // Read-only: bit i = 1 if motor i moves toward switch in positive direction
}

namespace mc {

HomeMode mc_hk_mode(Mechanism m) {
    if (m == Mechanism::Delta) {
        return HomeMode::Towers;
    }
    if ((m == Mechanism::Scara) || (m == Mechanism::Polar)) {
        return HomeMode::Joints;
    }
    return HomeMode::CartesianAxes;
}

bool mc_hk_home_cart(Mechanism m, float cart[3]) {
    if (!mc_kin_implemented(m)) {
        return false;
    }
    const float z_offset = mc_probe_offset_get(2U);
    if (m == Mechanism::Delta) {
        cart[0] = 0.0f;
        cart[1] = 0.0f;
        cart[2] = MC_DELTA_HEIGHT;
        return true;
    }
    if ((m == Mechanism::Scara) || (m == Mechanism::Polar)) {
        float motor[3];
        if (!mc_hk_home_motor(m, motor)) {
            return false;
        }
        float cart_xy[3];
        if (!mc_kin_forward(m, motor, cart_xy)) {
            return false;
        }
        cart[0] = cart_xy[0];
        cart[1] = cart_xy[1];
        cart[2] = -z_offset;
        return true;
    }
    // Cartesian and Core family
    cart[0] = 0.0f;
    cart[1] = 0.0f;
    cart[2] = -z_offset;
    return true;
}

bool mc_hk_home_motor(Mechanism m, float motor[3]) {
    if (!mc_kin_implemented(m)) {
        return false;
    }
    const float z_offset = mc_probe_offset_get(2U);
    if (m == Mechanism::Scara) {
        motor[0] = MC_SCARA_HOME_A_DEG;
        motor[1] = MC_SCARA_HOME_B_DEG;
        motor[2] = -z_offset;
        return true;
    }
    if (m == Mechanism::Polar) {
        motor[0] = MC_POLAR_HOME_R_MM;
        motor[1] = MC_POLAR_HOME_ANGLE_DEG;
        motor[2] = -z_offset;
        return true;
    }
    float cart[3];
    if (!mc_hk_home_cart(m, cart)) {
        return false;
    }
    return mc_kin_inverse(m, cart, motor);
}

int8_t mc_hk_motor_dir(Mechanism m, uint8_t motor) {
    if (motor > 2U) {
        return -1;
    }
    if (m == Mechanism::Delta) {
        return static_cast<int8_t>(MC_DELTA_HOME_DIR);
    }
    if (m == Mechanism::Scara) {
        if (motor == 0U) { return static_cast<int8_t>(MC_SCARA_HOME_DIR_A); }
        if (motor == 1U) { return static_cast<int8_t>(MC_SCARA_HOME_DIR_B); }
        return -1;
    }
    if (m == Mechanism::Polar) {
        if (motor == 0U) { return static_cast<int8_t>(MC_POLAR_HOME_DIR_R); }
        if (motor == 1U) { return static_cast<int8_t>(MC_POLAR_HOME_DIR_ANGLE); }
        return -1;
    }
    return -1;
}

bool mc_hk_axis_ratio(Mechanism m, uint8_t cart_axis, float ratio[3]) {
    if (!mc_kin_is_linear(m) || (cart_axis > 2U)) {
        return false;
    }
    float cart_unit[3]   = { 0.0f, 0.0f, 0.0f };
    float cart_origin[3] = { 0.0f, 0.0f, 0.0f };
    cart_unit[cart_axis] = 1.0f;

    float motor_unit[3];
    float motor_origin[3];
    if (!mc_kin_inverse(m, cart_unit, motor_unit) || !mc_kin_inverse(m, cart_origin, motor_origin)) {
        return false;
    }
    for (uint8_t i = 0U; i < 3U; ++i) {
        ratio[i] = motor_unit[i] - motor_origin[i];
    }
    return true;
}

float mc_hk_search_max(Mechanism m, uint8_t pin) {
    if (pin > 2U) {
        return 200.0f;
    }
    if (m == Mechanism::Delta) {
        return MC_DELTA_HOME_MAX_MM;
    }
    if (m == Mechanism::Scara) {
        if (pin < 2U) { return MC_SCARA_HOME_MAX_DEG; }
        return MC_HOME_MAX_Z_MM;
    }
    if (m == Mechanism::Polar) {
        if (pin == 0U) { return MC_POLAR_HOME_MAX_R_MM; }
        if (pin == 1U) { return MC_POLAR_HOME_MAX_ANGLE_DEG; }
        return MC_HOME_MAX_Z_MM;
    }
    constexpr float kMaxMm[3] = { MC_HOME_MAX_X_MM, MC_HOME_MAX_Y_MM, MC_HOME_MAX_Z_MM };
    return kMaxMm[pin];
}

float mc_hk_backoff(Mechanism m, uint8_t pin) {
    if (pin > 2U) {
        return 5.0f;
    }
    if (m == Mechanism::Delta) {
        return MC_DELTA_HOME_BACKOFF_MM;
    }
    constexpr float kBackoff[3] = { MC_HOME_BACKOFF_X_MM, MC_HOME_BACKOFF_Y_MM, MC_HOME_BACKOFF_Z_MM };
    return kBackoff[pin];
}

float mc_hk_fast_feed(Mechanism m, uint8_t pin) {
    if (pin > 2U) {
        return 5.0f;
    }
    if (m == Mechanism::Delta) {
        return MC_HOME_FAST_X_MM_S;
    }
    constexpr float kFast[3] = { MC_HOME_FAST_X_MM_S, MC_HOME_FAST_Y_MM_S, MC_HOME_FAST_Z_MM_S };
    return kFast[pin];
}

float mc_hk_slow_feed(Mechanism m, uint8_t pin) {
    if (pin > 2U) {
        return 1.0f;
    }
    if (m == Mechanism::Delta) {
        return MC_HOME_SLOW_X_MM_S;
    }
    constexpr float kSlow[3] = { MC_HOME_SLOW_X_MM_S, MC_HOME_SLOW_Y_MM_S, MC_HOME_SLOW_Z_MM_S };
    return kSlow[pin];
}

void mc_hk_init() {
    mc_dbg_667_hk_mode     = 0U;
    mc_dbg_668_hk_home_x_um = 0;
    mc_dbg_669_hk_home_y_um = 0;
    mc_dbg_670_hk_home_z_um = 0;
    mc_dbg_671_hk_home_a_um = 0;
    mc_dbg_672_hk_home_b_um = 0;
    mc_dbg_673_hk_home_c_um = 0;
    mc_dbg_674_hk_dir_mask = 0U;
}

void mc_hk_poll() {
    const Mechanism m = mc_kin_active();
    if (!mc_kin_implemented(m)) {
        mc_dbg_667_hk_mode     = 255U;
        mc_dbg_668_hk_home_x_um = 0;
        mc_dbg_669_hk_home_y_um = 0;
        mc_dbg_670_hk_home_z_um = 0;
        mc_dbg_671_hk_home_a_um = 0;
        mc_dbg_672_hk_home_b_um = 0;
        mc_dbg_673_hk_home_c_um = 0;
        mc_dbg_674_hk_dir_mask = 0U;
        return;
    }

    mc_dbg_667_hk_mode = static_cast<uint32_t>(mc_hk_mode(m));

    float cart[3]  = { 0.0f, 0.0f, 0.0f };
    float motor[3] = { 0.0f, 0.0f, 0.0f };
    if (mc_hk_home_cart(m, cart) && mc_hk_home_motor(m, motor)) {
        mc_dbg_668_hk_home_x_um = static_cast<int32_t>(lroundf(cart[0] * 1000.0f));
        mc_dbg_669_hk_home_y_um = static_cast<int32_t>(lroundf(cart[1] * 1000.0f));
        mc_dbg_670_hk_home_z_um = static_cast<int32_t>(lroundf(cart[2] * 1000.0f));
        mc_dbg_671_hk_home_a_um = static_cast<int32_t>(lroundf(motor[0] * 1000.0f));
        mc_dbg_672_hk_home_b_um = static_cast<int32_t>(lroundf(motor[1] * 1000.0f));
        mc_dbg_673_hk_home_c_um = static_cast<int32_t>(lroundf(motor[2] * 1000.0f));
    } else {
        mc_dbg_668_hk_home_x_um = 0;
        mc_dbg_669_hk_home_y_um = 0;
        mc_dbg_670_hk_home_z_um = 0;
        mc_dbg_671_hk_home_a_um = 0;
        mc_dbg_672_hk_home_b_um = 0;
        mc_dbg_673_hk_home_c_um = 0;
    }

    uint32_t dir_mask = 0U;
    for (uint8_t i = 0U; i < 3U; ++i) {
        if (mc_hk_motor_dir(m, i) > 0) {
            dir_mask |= (1U << i);
        }
    }
    mc_dbg_674_hk_dir_mask = dir_mask;
}

}  // namespace mc
