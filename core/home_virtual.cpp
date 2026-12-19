// Dual-mode homing layer and virtual limit switch model (step 15.7-B-3).
#include "home_virtual.h"
#include "home_kin.h"
#include "../config/mc_config.h"
#include "hal_time.h"
#include "homing.h"
#include "bltouch.h"
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_677_hv_apply      = 0U;  // Write-only: 1 = apply virtual initial distances from 678..680; auto-clears
volatile int32_t  mc_dbg_678_hv_dist_x_um  = 0;   // Write-only: initial distance of X pin switch (micrometers)
volatile int32_t  mc_dbg_679_hv_dist_y_um  = 0;   // Write-only: same for Y
volatile int32_t  mc_dbg_680_hv_dist_z_um  = 0;   // Write-only: same for Z
volatile uint32_t mc_dbg_681_hv_stuck_mask = 0U;  // Write-only: bit i = pin i switch permanently stuck HIGH
volatile uint32_t mc_dbg_682_hv_dead_mask  = 0U;  // Write-only: bit i = pin i switch permanently dead (always LOW)
volatile int32_t  mc_dbg_683_hv_rem_x_um   = 0;   // Read-only: remaining distance X pin switch (micrometers)
volatile int32_t  mc_dbg_684_hv_rem_y_um   = 0;   // Read-only: remaining distance Y
volatile int32_t  mc_dbg_685_hv_rem_z_um   = 0;   // Read-only: remaining distance Z
volatile uint32_t mc_dbg_686_hv_es_mask    = 0U;  // Read-only: virtual endstop state mask (bit i = 1 if pressed)
volatile uint32_t mc_dbg_687_hv_hits       = 0U;  // Read-only: virtual stop count
}

namespace mc {
namespace {

int32_t  g_dist_um[3] = { 0, 0, 0 };

bool     g_stage_busy         = false;
float    g_stage_ratio[3]     = { 0.0f, 0.0f, 0.0f };
uint8_t  g_stage_watch        = 0U;
float    g_stage_total_mm     = 0.0f;
float    g_stage_feed_mm_s    = 0.0f;
float    g_stage_travelled_mm = 0.0f;
uint32_t g_stage_last_ms      = 0U;

uint32_t g_hit_seq  = 0U;
uint8_t  g_hit_mask = 0U;

void reset_model() {
    const int32_t def_um = static_cast<int32_t>(lroundf(MC_HV_DEFAULT_DIST_MM * 1000.0f));
    g_dist_um[0] = def_um;
    g_dist_um[1] = def_um;
    g_dist_um[2] = def_um;
    mc_dbg_681_hv_stuck_mask = 0U;
    mc_dbg_682_hv_dead_mask  = 0U;
    g_stage_busy = false;
}

}  // namespace

void mc_hv_init() {
    reset_model();
    mc_dbg_677_hv_apply      = 0U;
    mc_dbg_678_hv_dist_x_um  = static_cast<int32_t>(lroundf(MC_HV_DEFAULT_DIST_MM * 1000.0f));
    mc_dbg_679_hv_dist_y_um  = static_cast<int32_t>(lroundf(MC_HV_DEFAULT_DIST_MM * 1000.0f));
    mc_dbg_680_hv_dist_z_um  = static_cast<int32_t>(lroundf(MC_HV_DEFAULT_DIST_MM * 1000.0f));
    mc_dbg_681_hv_stuck_mask = 0U;
    mc_dbg_682_hv_dead_mask  = 0U;
    mc_dbg_683_hv_rem_x_um   = g_dist_um[0];
    mc_dbg_684_hv_rem_y_um   = g_dist_um[1];
    mc_dbg_685_hv_rem_z_um   = g_dist_um[2];
    mc_dbg_686_hv_es_mask    = 0U;
    mc_dbg_687_hv_hits       = 0U;
    g_hit_seq = 0U;
    g_hit_mask = 0U;
}

bool mc_hv_active() {
    return mc_kin_virtual_get();
}

bool mc_hv_endstop(uint8_t pin) {
    if (pin > 2U) {
        return false;
    }
    const uint32_t stuck = mc_dbg_681_hv_stuck_mask & 0x7U;
    const uint32_t dead  = mc_dbg_682_hv_dead_mask & 0x7U;

    if ((stuck & (1U << pin)) != 0U) {
        return true;
    }
    if ((dead & (1U << pin)) != 0U) {
        return false;
    }
    if ((pin == 2U) && (mc_hk_mode(mc_kin_active()) != HomeMode::Towers)) {
        // step 15.7-B-4: virtual Z probe signal is active only when BLTouch pin is Deployed.
        // In Delta (Towers mode) pin 2 is the tower C switch, not a probe, so it uses the plain distance below.
        return (mc_bltouch_pin_state() == BltouchPin::Deployed) && (g_dist_um[2] <= 0);
    }
    return (g_dist_um[pin] <= 0);
}

void mc_hv_apply_motor_delta(const float dmotor[3]) {
    const Mechanism m = mc_kin_active();
    const HomeMode mode = mc_hk_mode(m);

    if (mode == HomeMode::CartesianAxes) {
        // Cartesian / Core linear: dmotor -> cartesian delta
        float cart_delta[3];
        float cart_origin[3] = { 0.0f, 0.0f, 0.0f };
        float motor_origin[3];
        if (mc_kin_inverse(m, cart_origin, motor_origin)) {
            float motor_moved[3];
            for (uint8_t i = 0U; i < 3U; ++i) {
                motor_moved[i] = motor_origin[i] + dmotor[i];
            }
            float cart_moved[3];
            if (mc_kin_forward(m, motor_moved, cart_moved)) {
                for (uint8_t i = 0U; i < 3U; ++i) {
                    cart_delta[i] = cart_moved[i] - cart_origin[i];
                }
                for (uint8_t i = 0U; i < 3U; ++i) {
                    // Moving in negative Cartesian direction reduces distance to switch
                    g_dist_um[i] += static_cast<int32_t>(lroundf(cart_delta[i] * 1000.0f));
                }
                return;
            }
        }
    }

    // Towers or Joints: directly adjust each motor carriage distance
    for (uint8_t i = 0U; i < 3U; ++i) {
        const int8_t dir = mc_hk_motor_dir(m, i);
        // Positive dmotor in home dir reduces distance to switch
        g_dist_um[i] -= static_cast<int32_t>(lroundf(dmotor[i] * static_cast<float>(dir) * 1000.0f));
    }
}

void mc_hv_stage_begin(const float ratio[3], uint8_t watch, float total_mm, float feed_mm_s) {
    for (uint8_t i = 0U; i < 3U; ++i) {
        g_stage_ratio[i] = ratio[i];
    }
    g_stage_watch        = watch & 0x7U;
    g_stage_total_mm     = total_mm;
    g_stage_feed_mm_s    = feed_mm_s;
    g_stage_travelled_mm = 0.0f;
    g_stage_last_ms      = mc_millis();
    g_stage_busy         = true;
}

void mc_hv_stage_poll() {
    if (!g_stage_busy) {
        return;
    }

    // First check: if watched pin is already pressed at start
    if (g_stage_watch != 0U) {
        uint8_t hit = 0U;
        for (uint8_t i = 0U; i < 3U; ++i) {
            if (((g_stage_watch >> i) & 1U) && mc_hv_endstop(i)) {
                hit |= (1U << i);
            }
        }
        if (hit != 0U) {
            g_hit_seq += 1U;
            g_hit_mask   = hit;
            g_stage_busy = false;
            return;
        }
    }

    const uint32_t now = mc_millis();
    const float dt_s = static_cast<float>(now - g_stage_last_ms) / 1000.0f;
    g_stage_last_ms = now;

    float step_mm = g_stage_feed_mm_s * dt_s;
    if ((g_stage_travelled_mm + step_mm) > g_stage_total_mm) {
        step_mm = g_stage_total_mm - g_stage_travelled_mm;
    }

    if (step_mm > 0.0f) {
        const float dmotor[3] = {
            g_stage_ratio[0] * step_mm,
            g_stage_ratio[1] * step_mm,
            g_stage_ratio[2] * step_mm
        };
        mc_hv_apply_motor_delta(dmotor);
        g_stage_travelled_mm += step_mm;

        if (g_stage_watch != 0U) {
            uint8_t hit = 0U;
            for (uint8_t i = 0U; i < 3U; ++i) {
                if (((g_stage_watch >> i) & 1U) && mc_hv_endstop(i)) {
                    hit |= (1U << i);
                }
            }
            if (hit != 0U) {
                g_hit_seq += 1U;
                g_hit_mask   = hit;
                g_stage_busy = false;
                return;
            }
        }
    }

    if (g_stage_travelled_mm >= g_stage_total_mm) {
        g_stage_busy = false;
    }
}

bool mc_hv_stage_busy() {
    return g_stage_busy;
}

uint32_t mc_hv_hit_seq() {
    return g_hit_seq;
}

uint8_t mc_hv_hit_mask() {
    return g_hit_mask;
}

uint32_t mc_hv_travelled_um() {
    return static_cast<uint32_t>(lroundf(g_stage_travelled_mm * 1000.0f));
}

void mc_hv_stage_abort() {
    g_stage_busy = false;
}

void mc_hv_poll() {
    if (mc_dbg_677_hv_apply == 1U) {
        mc_dbg_677_hv_apply = 0U;
        if (mc_kin_virtual_get() && !mc_homing_busy()) {
            g_dist_um[0] = mc_dbg_678_hv_dist_x_um;
            g_dist_um[1] = mc_dbg_679_hv_dist_y_um;
            g_dist_um[2] = mc_dbg_680_hv_dist_z_um;
        }
    }

    mc_dbg_683_hv_rem_x_um = g_dist_um[0];
    mc_dbg_684_hv_rem_y_um = g_dist_um[1];
    mc_dbg_685_hv_rem_z_um = g_dist_um[2];

    uint32_t es_mask = 0U;
    for (uint8_t i = 0U; i < 3U; ++i) {
        if (mc_hv_endstop(i)) {
            es_mask |= (1U << i);
        }
    }
    mc_dbg_686_hv_es_mask = es_mask;
    mc_dbg_687_hv_hits    = g_hit_seq;

    if (g_stage_busy) {
        mc_hv_stage_poll();
    }
}

}  // namespace mc
