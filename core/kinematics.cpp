// Kinematics layer and virtual test mode (steps 15.1 and 15.2).
// Converts Cartesian position (X, Y, Z mm) to motor position (A, B, C mm) and back.
// Axis E is not part of kinematics. No ST headers included here.
#include "kinematics.h"
#include "machine_state.h"
#include "motion_queue.h"
#include "stepper_out.h"
#include "error.h"
#include "bed_mesh.h"
#include "zcomp.h"
#include "motion_modes.h"
#include "soft_limits.h"
#include "home_virtual.h"
#include <math.h>
#include <stdlib.h>

// Debug variables; visible in CubeIDE with Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_632_kin_virtual_req = 0;   // Write-only: 1 = enable virtual mode, 0 = disable
volatile uint32_t mc_dbg_633_kin_test_sel    = 255; // Write-only: test mechanism ID (0..9 or 255 = default MC_KINEMATICS)
volatile uint32_t mc_dbg_634_kin_reset       = 0;   // Write-only: 1 = reset virtual step counters and block count
volatile uint32_t mc_dbg_635_kin_calc_req    = 0;   // Write-only: 1 = perform cartesian to motor and back math test
volatile int32_t  mc_dbg_636_kin_in_x_um     = 0;   // Write-only: calculation input X in um
volatile int32_t  mc_dbg_637_kin_in_y_um     = 0;   // Write-only: calculation input Y in um
volatile int32_t  mc_dbg_638_kin_in_z_um     = 0;   // Write-only: calculation input Z in um
volatile int32_t  mc_dbg_639_kin_out_a_um    = 0;   // Read-only: calculation output motor A in um
volatile int32_t  mc_dbg_640_kin_out_b_um    = 0;   // Read-only: calculation output motor B in um
volatile int32_t  mc_dbg_641_kin_out_c_um    = 0;   // Read-only: calculation output motor C in um
volatile int32_t  mc_dbg_642_kin_back_x_um   = 0;   // Read-only: round-trip forward output X in um
volatile int32_t  mc_dbg_643_kin_back_y_um   = 0;   // Read-only: round-trip forward output Y in um
volatile int32_t  mc_dbg_644_kin_back_z_um   = 0;   // Read-only: round-trip forward output Z in um
volatile uint32_t mc_dbg_645_kin_rt_err_um   = 0;   // Read-only: max round-trip absolute error in um
volatile uint32_t mc_dbg_646_kin_active      = 0;   // Read-only: active mechanism ID (0 to 9)
volatile uint32_t mc_dbg_647_kin_virtual_on  = 0;   // Read-only: 1 = virtual test mode active
volatile uint32_t mc_dbg_648_kin_result      = 0;   // Read-only: request result (0 none, 1 success, 2 motion busy, 3 killed, 4 mesh/zcomp active, 5 not implemented, 6 invalid param)
volatile int32_t  mc_dbg_649_kin_vsteps_a    = 0;   // Read-only: signed virtual steps motor A
volatile int32_t  mc_dbg_650_kin_vsteps_b    = 0;   // Read-only: signed virtual steps motor B
volatile int32_t  mc_dbg_651_kin_vsteps_c    = 0;   // Read-only: signed virtual steps motor C
volatile int32_t  mc_dbg_652_kin_vsteps_e    = 0;   // Read-only: signed virtual steps extruder E
volatile uint32_t mc_dbg_653_kin_vblocks     = 0;   // Read-only: virtual motion block count
volatile int32_t  mc_dbg_654_kin_vpos_x_um = 0;   // Read-only: Cartesian X in um rebuilt from the virtual step counters (forward kinematics of the active mechanism). 0 when virtual mode is off
volatile int32_t  mc_dbg_655_kin_vpos_y_um = 0;   // Read-only: Cartesian Y in um, same rule
volatile int32_t  mc_dbg_656_kin_vpos_z_um = 0;   // Read-only: Cartesian Z in um, same rule
volatile uint32_t mc_dbg_659_kin_ws_req     = 0;   // Write-only: 1 = perform workspace shape check
volatile uint32_t mc_dbg_660_kin_ws_result  = 0;   // Read-only: last check result: 0 none, 1 allowed, 2 XY shape refused, 3 Z refused, 4 invalid mechanism or request
volatile uint32_t mc_dbg_661_kin_ws_force   = 0;   // Write-only: 1 = consider all axes active in virtual mode without homing
volatile uint32_t mc_dbg_662_kin_ws_refused = 0;   // Read-only: count of moves or segments refused due to XY workspace shape (refuse code 3)
}

namespace mc {
namespace {

constexpr uint32_t kTestSelNone = 255U;

bool     g_virtual     = false;
uint32_t g_sel_applied = kTestSelNone;
int32_t  g_vsteps[4]   = { 0, 0, 0, 0 };
uint32_t g_vblocks     = 0U;
float    g_saved_pos[4]= { 0.0f, 0.0f, 0.0f, 0.0f };

bool finite3(const float cart[3]) {
    return isfinite(cart[0]) && isfinite(cart[1]) && isfinite(cart[2]);
}

int32_t to_um(float mm) {
    return lroundf(mm * 1000.0f);
}

// ---- Delta (step 15.4) ----
constexpr float kDegToRad = 0.01745329252f;
static_assert(MC_DELTA_DIAGONAL_ROD > MC_DELTA_RADIUS, "MC_DELTA_DIAGONAL_ROD must be longer than MC_DELTA_RADIUS");
static_assert(MC_KIN_SEG_MM > 0.0f, "MC_KIN_SEG_MM must be positive");
static_assert(MC_KIN_MAX_SEGMENTS >= 1U, "MC_KIN_MAX_SEGMENTS must be at least 1");

float g_tower_x[3]   = { 0.0f, 0.0f, 0.0f };   // Tower XY positions (mm), filled once by delta_prepare()
float g_tower_y[3]   = { 0.0f, 0.0f, 0.0f };
bool  g_tower_ready  = false;
float g_vorigin[3]   = { 0.0f, 0.0f, 0.0f };   // Cartesian XYZ at the start of virtual step counting (set when virtual mode starts and on counter reset)

void delta_prepare() {
    if (g_tower_ready) { return; }
    const float ang[3]  = { MC_DELTA_TOWER_ANGLE_A, MC_DELTA_TOWER_ANGLE_B, MC_DELTA_TOWER_ANGLE_C };
    const float trim[3] = { MC_DELTA_RADIUS_TRIM_A, MC_DELTA_RADIUS_TRIM_B, MC_DELTA_RADIUS_TRIM_C };
    for (uint8_t i = 0U; i < 3U; ++i) {
        const float r = MC_DELTA_RADIUS + trim[i];
        g_tower_x[i] = r * cosf(ang[i] * kDegToRad);
        g_tower_y[i] = r * sinf(ang[i] * kDegToRad);
    }
    g_tower_ready = true;
}

// Cartesian (x, y, z) to carriage heights. motor[i] = z + sqrt(rod^2 - dx^2 - dy^2). false if a rod cannot reach.
bool delta_inverse(const float cart[3], float motor[3]) {
    delta_prepare();
    const float rod2 = MC_DELTA_DIAGONAL_ROD * MC_DELTA_DIAGONAL_ROD;
    for (uint8_t i = 0U; i < 3U; ++i) {
        const float dx = cart[0] - g_tower_x[i];
        const float dy = cart[1] - g_tower_y[i];
        const float r2 = rod2 - (dx * dx) - (dy * dy);
        if (!(r2 > 1.0e-4f)) { return false; }
        motor[i] = cart[2] + sqrtf(r2);
    }
    return true;
}

// Carriage heights to Cartesian (x, y, z): intersection of three spheres (radius = rod length) centered at the three carriage joints. The lower solution is the nozzle.
bool delta_forward(const float motor[3], float cart[3]) {
    delta_prepare();
    const float rod2 = MC_DELTA_DIAGONAL_ROD * MC_DELTA_DIAGONAL_ROD;
    const float p1[3] = { g_tower_x[0], g_tower_y[0], motor[0] };
    const float p2[3] = { g_tower_x[1], g_tower_y[1], motor[1] };
    const float p3[3] = { g_tower_x[2], g_tower_y[2], motor[2] };

    float v21[3] = { p2[0] - p1[0], p2[1] - p1[1], p2[2] - p1[2] };
    const float d = sqrtf((v21[0] * v21[0]) + (v21[1] * v21[1]) + (v21[2] * v21[2]));
    if (!(d > 1.0e-3f)) { return false; }
    const float ex[3] = { v21[0] / d, v21[1] / d, v21[2] / d };

    const float v31[3] = { p3[0] - p1[0], p3[1] - p1[1], p3[2] - p1[2] };
    const float i_val = (ex[0] * v31[0]) + (ex[1] * v31[1]) + (ex[2] * v31[2]);
    float t[3] = { v31[0] - (i_val * ex[0]), v31[1] - (i_val * ex[1]), v31[2] - (i_val * ex[2]) };
    const float tn = sqrtf((t[0] * t[0]) + (t[1] * t[1]) + (t[2] * t[2]));
    if (!(tn > 1.0e-3f)) { return false; }
    const float ey[3] = { t[0] / tn, t[1] / tn, t[2] / tn };
    const float ez[3] = { (ex[1] * ey[2]) - (ex[2] * ey[1]),
                          (ex[2] * ey[0]) - (ex[0] * ey[2]),
                          (ex[0] * ey[1]) - (ex[1] * ey[0]) };
    const float j_val = (ey[0] * v31[0]) + (ey[1] * v31[1]) + (ey[2] * v31[2]);

    const float x = d * 0.5f;                                                   // all three spheres have the same radius
    const float y = ((i_val * i_val) + (j_val * j_val) - (2.0f * i_val * x)) / (2.0f * j_val);
    const float z2 = rod2 - (x * x) - (y * y);
    if (!(z2 > 1.0e-4f)) { return false; }
    const float z = sqrtf(z2);

    float base[3];
    for (uint8_t k = 0U; k < 3U; ++k) {
        base[k] = p1[k] + (x * ex[k]) + (y * ey[k]);
    }
    const float up   = base[2] + (z * ez[2]);
    const float down = base[2] - (z * ez[2]);
    const float sgn  = (up < down) ? 1.0f : -1.0f;   // pick the lower solution (nozzle is below the carriages)
    for (uint8_t k = 0U; k < 3U; ++k) {
        cart[k] = base[k] + (sgn * z * ez[k]);
    }
    return true;
}

// ---- SCARA (step 15.5) ----
static_assert(MC_SCARA_LINK1_MM > 0.0f, "MC_SCARA_LINK1_MM must be positive");
static_assert(MC_SCARA_LINK2_MM > 0.0f, "MC_SCARA_LINK2_MM must be positive");
static_assert((MC_SCARA_ELBOW_SIGN == 1) || (MC_SCARA_ELBOW_SIGN == -1), "MC_SCARA_ELBOW_SIGN must be 1 or -1");

// Cartesian (x, y, z) to motor angles A (shoulder, deg) and B (elbow relative to arm 1, deg). motor[2] = z.
// Returns false if the Cartesian point is out of reach or near singularity.
bool scara_inverse(const float cart[3], float motor[3]) {
    const float dx = cart[0] - MC_SCARA_BASE_X_MM;
    const float dy = cart[1] - MC_SCARA_BASE_Y_MM;
    const float r2 = (dx * dx) + (dy * dy);
    const float l1 = MC_SCARA_LINK1_MM;
    const float l2 = MC_SCARA_LINK2_MM;
    const float c  = (r2 - (l1 * l1) - (l2 * l2)) / (2.0f * l1 * l2);
    if ((c > 0.9999f) || (c < -0.9999f)) { return false; }
    const float theta2 = static_cast<float>(MC_SCARA_ELBOW_SIGN) * acosf(c);
    const float theta1 = atan2f(dy, dx) - atan2f(l2 * sinf(theta2), l1 + (l2 * cosf(theta2)));
    constexpr float kRadToDeg = 57.295779513f;
    motor[0] = theta1 * kRadToDeg;
    motor[1] = theta2 * kRadToDeg;
    motor[2] = cart[2];
    return true;
}

// Motor angles A (shoulder, deg) and B (elbow, deg) to Cartesian (x, y, z).
bool scara_forward(const float motor[3], float cart[3]) {
    const float t1 = motor[0] * kDegToRad;
    const float t2 = motor[1] * kDegToRad;
    const float l1 = MC_SCARA_LINK1_MM;
    const float l2 = MC_SCARA_LINK2_MM;
    cart[0] = MC_SCARA_BASE_X_MM + (l1 * cosf(t1)) + (l2 * cosf(t1 + t2));
    cart[1] = MC_SCARA_BASE_Y_MM + (l1 * sinf(t1)) + (l2 * sinf(t1 + t2));
    cart[2] = motor[2];
    return true;
}

// ---- Polar (step 15.6) ----
static_assert(MC_POLAR_MIN_RADIUS_MM > 0.0f, "MC_POLAR_MIN_RADIUS_MM must be positive");

// Cartesian (x, y, z) to polar radius r (mm) and angle theta (deg). motor[2] = z.
// theta is normalized into [MC_POLAR_ANGLE_CUT_DEG, MC_POLAR_ANGLE_CUT_DEG + 360) degrees.
// Returns false if radius is smaller than MC_POLAR_MIN_RADIUS_MM.
// Note: When a motion passes through or near the polar cut line or center, motor B angle
// might jump between segments. Current motion_cmd.cpp will reject moves with too large step jumps
// with code 7 (move too large). This behavior is acceptable; no extra logic needed.
bool polar_inverse(const float cart[3], float motor[3]) {
    const float dx = cart[0] - MC_POLAR_CENTER_X_MM;
    const float dy = cart[1] - MC_POLAR_CENTER_Y_MM;
    const float r  = sqrtf((dx * dx) + (dy * dy));
    if (r < MC_POLAR_MIN_RADIUS_MM) { return false; }
    constexpr float kRadToDeg = 57.295779513f;
    float theta = atan2f(dy, dx) * kRadToDeg;
    const float cut_min = MC_POLAR_ANGLE_CUT_DEG;
    const float cut_max = cut_min + 360.0f;
    while (theta < cut_min) { theta += 360.0f; }
    while (theta >= cut_max) { theta -= 360.0f; }
    motor[0] = r;
    motor[1] = theta;
    motor[2] = cart[2];
    return true;
}

// Motor radius r (mm) and angle theta (deg) to Cartesian (x, y, z).
bool polar_forward(const float motor[3], float cart[3]) {
    const float r     = motor[0];
    const float theta = motor[1] * kDegToRad;
    cart[0] = MC_POLAR_CENTER_X_MM + (r * cosf(theta));
    cart[1] = MC_POLAR_CENTER_Y_MM + (r * sinf(theta));
    cart[2] = motor[2];
    return true;
}

// Rebuilds Cartesian XYZ from the virtual step counters (debug variables 654 to 656).
void update_vpos() {
    if (!g_virtual) {
        mc_dbg_654_kin_vpos_x_um = 0;
        mc_dbg_655_kin_vpos_y_um = 0;
        mc_dbg_656_kin_vpos_z_um = 0;
        return;
    }
    const Mechanism m = mc_kin_active();
    float start_motor[3];
    float motor_now[3];
    float cart_now[3];
    if (!mc_kin_inverse(m, g_vorigin, start_motor)) {
        mc_dbg_654_kin_vpos_x_um = 0;
        mc_dbg_655_kin_vpos_y_um = 0;
        mc_dbg_656_kin_vpos_z_um = 0;
        return;
    }
    for (uint8_t i = 0U; i < 3U; ++i) {
        const float spmm = mc_mode_spmm_get(i);
        const int32_t s0 = lroundf(start_motor[i] * spmm);
        motor_now[i] = static_cast<float>(s0 + g_vsteps[i]) / spmm;
    }
    if (!mc_kin_forward(m, motor_now, cart_now)) {
        mc_dbg_654_kin_vpos_x_um = 0;
        mc_dbg_655_kin_vpos_y_um = 0;
        mc_dbg_656_kin_vpos_z_um = 0;
        return;
    }
    mc_dbg_654_kin_vpos_x_um = to_um(cart_now[0]);
    mc_dbg_655_kin_vpos_y_um = to_um(cart_now[1]);
    mc_dbg_656_kin_vpos_z_um = to_um(cart_now[2]);
}

void publish() {
    mc_dbg_646_kin_active     = static_cast<uint32_t>(mc_kin_active());
    mc_dbg_647_kin_virtual_on = g_virtual ? 1U : 0U;
    mc_dbg_649_kin_vsteps_a   = g_vsteps[0];
    mc_dbg_650_kin_vsteps_b   = g_vsteps[1];
    mc_dbg_651_kin_vsteps_c   = g_vsteps[2];
    mc_dbg_652_kin_vsteps_e   = g_vsteps[3];
    mc_dbg_653_kin_vblocks    = g_vblocks;
}

bool try_enter() {
    if (mc_is_killed()) {
        mc_dbg_632_kin_virtual_req = 0U;
        mc_dbg_648_kin_result = 3U;   // Refused: killed
        return false;
    }
    if (mc_motion_busy() || mc_mq_busy()) {
        mc_dbg_632_kin_virtual_req = 0U;
        mc_dbg_648_kin_result = 2U;   // Refused: motion busy
        return false;
    }
    if (mc_mesh_enabled_get() || (mc_zcomp_applied() != 0.0f) || (mc_zcomp_baby_pending_steps() != 0)) {
        mc_dbg_632_kin_virtual_req = 0U;
        mc_dbg_648_kin_result = 4U;   // Refused: bed mesh or Z comp active
        return false;
    }

    for (uint8_t i = 0U; i < 4U; ++i) {
        g_saved_pos[i] = mc_position_get(i);
        g_vsteps[i]    = 0;
    }
    g_vorigin[0] = g_saved_pos[0];
    g_vorigin[1] = g_saved_pos[1];
    g_vorigin[2] = g_saved_pos[2];
    g_vblocks = 0U;
    mc_motor_disable_all();
    g_virtual = true;
    mc_dbg_648_kin_result = 1U;   // Success
    return true;
}

void leave() {
    for (uint8_t i = 0U; i < 4U; ++i) {
        mc_position_set(i, g_saved_pos[i]);
    }
    g_virtual = false;
    mc_dbg_661_kin_ws_force = 0U;
    mc_dbg_648_kin_result = 1U;   // Success
}

void do_calc() {
    mc_dbg_635_kin_calc_req = 0U;
    Mechanism m;
    if (mc_dbg_633_kin_test_sel < kMechCount) {
        m = static_cast<Mechanism>(mc_dbg_633_kin_test_sel);
    } else if (mc_dbg_633_kin_test_sel == kTestSelNone) {
        m = static_cast<Mechanism>(MC_KINEMATICS);
    } else {
        mc_dbg_648_kin_result = 6U;
        return;
    }

    if (!mc_kin_implemented(m)) {
        mc_dbg_648_kin_result = 5U;
        return;
    }

    const float cart_in[3] = {
        static_cast<float>(mc_dbg_636_kin_in_x_um) / 1000.0f,
        static_cast<float>(mc_dbg_637_kin_in_y_um) / 1000.0f,
        static_cast<float>(mc_dbg_638_kin_in_z_um) / 1000.0f
    };
    float motor_out[3];
    float cart_back[3];

    if (!mc_kin_inverse(m, cart_in, motor_out) || !mc_kin_forward(m, motor_out, cart_back)) {
        mc_dbg_648_kin_result = 5U;
        return;
    }

    mc_dbg_639_kin_out_a_um  = to_um(motor_out[0]);
    mc_dbg_640_kin_out_b_um  = to_um(motor_out[1]);
    mc_dbg_641_kin_out_c_um  = to_um(motor_out[2]);
    mc_dbg_642_kin_back_x_um = to_um(cart_back[0]);
    mc_dbg_643_kin_back_y_um = to_um(cart_back[1]);
    mc_dbg_644_kin_back_z_um = to_um(cart_back[2]);

    const int32_t err_x = labs(mc_dbg_642_kin_back_x_um - mc_dbg_636_kin_in_x_um);
    const int32_t err_y = labs(mc_dbg_643_kin_back_y_um - mc_dbg_637_kin_in_y_um);
    const int32_t err_z = labs(mc_dbg_644_kin_back_z_um - mc_dbg_638_kin_in_z_um);
    int32_t max_err = err_x;
    if (err_y > max_err) { max_err = err_y; }
    if (err_z > max_err) { max_err = err_z; }

    mc_dbg_645_kin_rt_err_um = static_cast<uint32_t>(max_err);
    mc_dbg_648_kin_result = 1U;
}

// Workspace limits validation static assertions (step 15.7 part A)
constexpr float kScaraLinkDiff = (MC_SCARA_LINK1_MM > MC_SCARA_LINK2_MM) ?
    (MC_SCARA_LINK1_MM - MC_SCARA_LINK2_MM) : (MC_SCARA_LINK2_MM - MC_SCARA_LINK1_MM);
static_assert((MC_SCARA_WORK_MIN_RADIUS_MM > kScaraLinkDiff) &&
              (MC_SCARA_WORK_MIN_RADIUS_MM < MC_SCARA_WORK_MAX_RADIUS_MM),
              "MC_SCARA_WORK_MIN_RADIUS_MM must be > |link1 - link2| and < MC_SCARA_WORK_MAX_RADIUS_MM");
static_assert(MC_SCARA_WORK_MAX_RADIUS_MM < (MC_SCARA_LINK1_MM + MC_SCARA_LINK2_MM),
              "MC_SCARA_WORK_MAX_RADIUS_MM must be < link1 + link2");
static_assert((MC_POLAR_WORK_MIN_RADIUS_MM >= MC_POLAR_MIN_RADIUS_MM) &&
              (MC_POLAR_WORK_MIN_RADIUS_MM < MC_POLAR_WORK_MAX_RADIUS_MM),
              "MC_POLAR_WORK_MIN_RADIUS_MM must be >= MC_POLAR_MIN_RADIUS_MM and < MC_POLAR_WORK_MAX_RADIUS_MM");

void do_ws_calc() {
    mc_dbg_659_kin_ws_req = 0U;
    Mechanism m;
    if (mc_dbg_633_kin_test_sel < kMechCount) {
        m = static_cast<Mechanism>(mc_dbg_633_kin_test_sel);
    } else if (mc_dbg_633_kin_test_sel == kTestSelNone) {
        m = static_cast<Mechanism>(MC_KINEMATICS);
    } else {
        mc_dbg_660_kin_ws_result = 4U;
        return;
    }

    if (!mc_kin_implemented(m)) {
        mc_dbg_660_kin_ws_result = 4U;
        return;
    }

    const float in_x = static_cast<float>(mc_dbg_636_kin_in_x_um) / 1000.0f;
    const float in_y = static_cast<float>(mc_dbg_637_kin_in_y_um) / 1000.0f;
    const float in_z = static_cast<float>(mc_dbg_638_kin_in_z_um) / 1000.0f;

    if (!mc_kin_area_allows_xy(m, in_x, in_y)) {
        mc_dbg_660_kin_ws_result = 2U;   // XY shape refused
        return;
    }

    const float z_min = mc_softlimit_min_get(2U);
    const float z_max = mc_softlimit_max_get(2U);
    if (!isfinite(in_z) || (in_z < z_min) || (in_z > z_max)) {
        mc_dbg_660_kin_ws_result = 3U;   // Z refused
        return;
    }

    mc_dbg_660_kin_ws_result = 1U;       // Allowed
}

}  // namespace

bool mc_kin_implemented(Mechanism m) {
    switch (m) {
        case Mechanism::Cartesian:
        case Mechanism::CoreXY:
        case Mechanism::CoreXZ:
        case Mechanism::CoreYZ:
        case Mechanism::CoreXYInv:
        case Mechanism::CoreXZInv:
        case Mechanism::CoreYZInv:
        case Mechanism::Delta:
        case Mechanism::Scara:
        case Mechanism::Polar:
            return true;
        default:
            return false;
    }
}

bool mc_kin_is_linear(Mechanism m) {
    switch (m) {
        case Mechanism::Cartesian:
        case Mechanism::CoreXY:
        case Mechanism::CoreXZ:
        case Mechanism::CoreYZ:
        case Mechanism::CoreXYInv:
        case Mechanism::CoreXZInv:
        case Mechanism::CoreYZInv:
            return true;
        default:
            return false;
    }
}

Mechanism mc_kin_active() {
    if (g_virtual && (g_sel_applied < kMechCount)) {
        return static_cast<Mechanism>(g_sel_applied);
    }
    return static_cast<Mechanism>(MC_KINEMATICS);
}

bool mc_kin_inverse(Mechanism m, const float cart[3], float motor[3]) {
    if (!mc_kin_implemented(m) || !finite3(cart)) { return false; }
    if (m == Mechanism::Delta) { return delta_inverse(cart, motor); }
    if (m == Mechanism::Scara) { return scara_inverse(cart, motor); }
    if (m == Mechanism::Polar) { return polar_inverse(cart, motor); }
    const float x = cart[0];
    const float y = cart[1];
    const float z = cart[2];
    switch (m) {
        case Mechanism::Cartesian: motor[0] = x;     motor[1] = y;     motor[2] = z;     break;
        case Mechanism::CoreXY:    motor[0] = x + y; motor[1] = x - y; motor[2] = z;     break;
        case Mechanism::CoreXZ:    motor[0] = x + z; motor[1] = y;     motor[2] = x - z; break;
        case Mechanism::CoreYZ:    motor[0] = x;     motor[1] = y + z; motor[2] = y - z; break;
        case Mechanism::CoreXYInv: motor[0] = x - y; motor[1] = x + y; motor[2] = z;     break;
        case Mechanism::CoreXZInv: motor[0] = x - z; motor[1] = y;     motor[2] = x + z; break;
        case Mechanism::CoreYZInv: motor[0] = x;     motor[1] = y - z; motor[2] = y + z; break;
        default: return false;
    }
    return true;
}

bool mc_kin_forward(Mechanism m, const float motor[3], float cart[3]) {
    if (!mc_kin_implemented(m) || !finite3(motor)) { return false; }
    if (m == Mechanism::Delta) { return delta_forward(motor, cart); }
    if (m == Mechanism::Scara) { return scara_forward(motor, cart); }
    if (m == Mechanism::Polar) { return polar_forward(motor, cart); }
    const float a = motor[0];
    const float b = motor[1];
    const float c = motor[2];
    switch (m) {
        case Mechanism::Cartesian: cart[0] = a;                cart[1] = b;                cart[2] = c;                break;
        case Mechanism::CoreXY:    cart[0] = (a + b) * 0.5f;   cart[1] = (a - b) * 0.5f;   cart[2] = c;                break;
        case Mechanism::CoreXZ:    cart[0] = (a + c) * 0.5f;   cart[1] = b;                cart[2] = (a - c) * 0.5f;   break;
        case Mechanism::CoreYZ:    cart[0] = a;                cart[1] = (b + c) * 0.5f;   cart[2] = (b - c) * 0.5f;   break;
        case Mechanism::CoreXYInv: cart[0] = (a + b) * 0.5f;   cart[1] = (b - a) * 0.5f;   cart[2] = c;                break;
        case Mechanism::CoreXZInv: cart[0] = (a + c) * 0.5f;   cart[1] = b;                cart[2] = (c - a) * 0.5f;   break;
        case Mechanism::CoreYZInv: cart[0] = a;                cart[1] = (b + c) * 0.5f;   cart[2] = (c - b) * 0.5f;   break;
        default: return false;
    }
    return true;
}

bool mc_kin_virtual_get() {
    return g_virtual;
}

void mc_kin_virtual_account(const uint32_t steps[4], uint8_t dir_mask) {
    // step 15.7-B-3 fix: update virtual step counters and limit switch model
    if (!g_virtual) { return; }
    float dmotor[3] = { 0.0f, 0.0f, 0.0f };
    bool any_motor = false;
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (steps[i] != 0U) {
            const bool pos = ((dir_mask & (1U << i)) != 0U);
            if (pos) {
                g_vsteps[i] += static_cast<int32_t>(steps[i]);
            } else {
                g_vsteps[i] -= static_cast<int32_t>(steps[i]);
            }
            if (i < 3U) {
                const float spmm = mc_mode_spmm_get(i);
                if (spmm > 0.0f) {
                    dmotor[i] = (pos ? static_cast<float>(steps[i]) : -static_cast<float>(steps[i])) / spmm;
                    any_motor = true;
                }
            }
        }
    }
    if (any_motor) {
        mc_hv_apply_motor_delta(dmotor);
    }
    g_vblocks += 1U;
}

void mc_kin_init() {
    mc_dbg_632_kin_virtual_req = 0U;
    mc_dbg_633_kin_test_sel    = kTestSelNone;
    mc_dbg_634_kin_reset       = 0U;
    mc_dbg_635_kin_calc_req    = 0U;
    mc_dbg_636_kin_in_x_um     = 0;
    mc_dbg_637_kin_in_y_um     = 0;
    mc_dbg_638_kin_in_z_um     = 0;
    mc_dbg_639_kin_out_a_um    = 0;
    mc_dbg_640_kin_out_b_um    = 0;
    mc_dbg_641_kin_out_c_um    = 0;
    mc_dbg_642_kin_back_x_um   = 0;
    mc_dbg_643_kin_back_y_um   = 0;
    mc_dbg_644_kin_back_z_um   = 0;
    mc_dbg_645_kin_rt_err_um   = 0U;
    mc_dbg_648_kin_result      = 0U;
    mc_dbg_654_kin_vpos_x_um   = 0;
    mc_dbg_655_kin_vpos_y_um   = 0;
    mc_dbg_656_kin_vpos_z_um   = 0;
    mc_dbg_659_kin_ws_req     = 0U;
    mc_dbg_660_kin_ws_result  = 0U;
    mc_dbg_661_kin_ws_force   = 0U;
    mc_dbg_662_kin_ws_refused = 0U;

    g_virtual     = false;
    g_sel_applied = kTestSelNone;
    g_vblocks     = 0U;
    g_vorigin[0]  = 0.0f;
    g_vorigin[1]  = 0.0f;
    g_vorigin[2]  = 0.0f;
    for (uint8_t i = 0U; i < 4U; ++i) {
        g_vsteps[i]    = 0;
        g_saved_pos[i] = 0.0f;
    }
    publish();
}

bool mc_kin_area_allows_xy(Mechanism m, float x, float y) {
    if (!isfinite(x) || !isfinite(y) || !mc_kin_implemented(m)) {
        return false;
    }
    switch (m) {
        case Mechanism::Cartesian:
        case Mechanism::CoreXY:
        case Mechanism::CoreXZ:
        case Mechanism::CoreYZ:
        case Mechanism::CoreXYInv:
        case Mechanism::CoreXZInv:
        case Mechanism::CoreYZInv:
            return true;
        case Mechanism::Delta: {
            const float r2 = (x * x) + (y * y);
            constexpr float rmax = MC_DELTA_PRINTABLE_RADIUS;
            return r2 <= (rmax * rmax);
        }
        case Mechanism::Scara: {
            const float dx = x - MC_SCARA_BASE_X_MM;
            const float dy = y - MC_SCARA_BASE_Y_MM;
            const float r  = sqrtf((dx * dx) + (dy * dy));
            return (r >= MC_SCARA_WORK_MIN_RADIUS_MM) && (r <= MC_SCARA_WORK_MAX_RADIUS_MM);
        }
        case Mechanism::Polar: {
            const float dx = x - MC_POLAR_CENTER_X_MM;
            const float dy = y - MC_POLAR_CENTER_Y_MM;
            const float r  = sqrtf((dx * dx) + (dy * dy));
            return (r >= MC_POLAR_WORK_MIN_RADIUS_MM) && (r <= MC_POLAR_WORK_MAX_RADIUS_MM);
        }
        default:
            return false;
    }
}

void mc_kin_poll() {
    // 1) mc_dbg_632_kin_virtual_req
    if (mc_dbg_632_kin_virtual_req > 1U) {
        mc_dbg_632_kin_virtual_req = g_virtual ? 1U : 0U;
        mc_dbg_648_kin_result = 6U;
    } else if ((mc_dbg_632_kin_virtual_req == 1U) && !g_virtual) {
        try_enter();
    } else if ((mc_dbg_632_kin_virtual_req == 0U) && g_virtual) {
        leave();
    }

    // 2) mc_dbg_633_kin_test_sel
    if (mc_dbg_633_kin_test_sel != g_sel_applied) {
        const uint32_t sel = mc_dbg_633_kin_test_sel;
        if (sel == kTestSelNone) {
            g_sel_applied = sel;
            mc_dbg_648_kin_result = 1U;
        } else if (sel < kMechCount) {
            const Mechanism m = static_cast<Mechanism>(sel);
            if (mc_kin_implemented(m)) {
                g_sel_applied = sel;
                mc_dbg_648_kin_result = 1U;
            } else {
                mc_dbg_633_kin_test_sel = g_sel_applied;
                mc_dbg_648_kin_result = 5U;
            }
        } else {
            mc_dbg_633_kin_test_sel = g_sel_applied;
            mc_dbg_648_kin_result = 6U;
        }
    }

    // 3) mc_dbg_634_kin_reset
    if (mc_dbg_634_kin_reset == 1U) {
        for (uint8_t i = 0U; i < 4U; ++i) {
            g_vsteps[i] = 0;
        }
        g_vblocks = 0U;
        g_vorigin[0] = mc_position_get(0U);
        g_vorigin[1] = mc_position_get(1U);
        g_vorigin[2] = mc_position_get(2U);
        mc_dbg_634_kin_reset = 0U;
        mc_dbg_648_kin_result = 1U;
    } else if (mc_dbg_634_kin_reset > 1U) {
        mc_dbg_634_kin_reset = 0U;
        mc_dbg_648_kin_result = 6U;
    }

    // 4) mc_dbg_635_kin_calc_req
    if (mc_dbg_635_kin_calc_req == 1U) {
        do_calc();
    } else if (mc_dbg_635_kin_calc_req > 1U) {
        mc_dbg_635_kin_calc_req = 0U;
        mc_dbg_648_kin_result = 6U;
    }

    // 5) mc_dbg_659_kin_ws_req
    if (mc_dbg_659_kin_ws_req == 1U) {
        do_ws_calc();
    } else if (mc_dbg_659_kin_ws_req > 1U) {
        mc_dbg_659_kin_ws_req = 0U;
        mc_dbg_660_kin_ws_result = 4U;
    }

    if (!g_virtual) {
        mc_dbg_661_kin_ws_force = 0U;
    }

    // 6) publish
    update_vpos();
    publish();
}

}  // namespace mc
