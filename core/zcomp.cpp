// Implementation of shared Z-compensation module (steps 14.3 & 14.5) + debug variables.
#include "zcomp.h"
#include "bed_mesh.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "probe.h"
#include <cmath>
#include <algorithm>

extern "C" {
volatile int32_t  mc_dbg_600_ml_corr_um      = 0;  // Current Z compensation applied (micrometers)
volatile uint32_t mc_dbg_603_ml_refused      = 0;  // Refusal count due to Z safety limit
volatile int32_t  mc_dbg_612_bs_total_um     = 0;  // Current babystep total (micrometers)
volatile int32_t  mc_dbg_613_bs_applied_um   = 0;  // Portion of babystep applied to motor (micrometers)
volatile int32_t  mc_dbg_614_bs_pending_steps = 0; // Remaining Z steps for babystep application
volatile uint32_t mc_dbg_615_bs_cmd_cnt     = 0;  // Accepted M290 and UI button count
volatile uint32_t mc_dbg_616_bs_refused     = 0;  // Refused M290 command count
volatile uint32_t mc_dbg_617_bs_commit_cnt  = 0;  // Successful M290 P1 count
}

namespace mc {
namespace {

float g_comp_applied = 0.0f;     // Current compensation applied to motors (mm)
float g_baby_total   = 0.0f;     // Total requested babystep (mm)
float g_baby_applied = 0.0f;     // Babystep applied to motor (mm)
int32_t g_bs_pending_steps = 0;   // Pending Z steps for babystep application

}  // namespace

void mc_zcomp_init() {
    g_comp_applied     = 0.0f;
    g_baby_total       = 0.0f;
    g_baby_applied     = 0.0f;
    g_bs_pending_steps = 0;
    mc_dbg_600_ml_corr_um      = 0;
    mc_dbg_612_bs_total_um     = 0;
    mc_dbg_613_bs_applied_um   = 0;
    mc_dbg_614_bs_pending_steps = 0;
    mc_dbg_615_bs_cmd_cnt     = 0U;
    mc_dbg_616_bs_refused     = 0U;
    mc_dbg_617_bs_commit_cnt  = 0U;
}

float mc_zcomp_target(float x_nozzle, float y_nozzle, float z_logical) {
    float mesh_corr = 0.0f;
    if (mc_mesh_enabled_get()) {
        mesh_corr = mc_mesh_interpolate(x_nozzle, y_nozzle);
        const float fade = mc_mesh_fade_get();
        if ((fade > 0.0f) && (z_logical > 0.0f)) {
            if (z_logical >= fade) {
                mesh_corr = 0.0f;
            } else {
                const float factor = 1.0f - (z_logical / fade);
                mesh_corr *= factor;
            }
        }
    }

    float total_comp = mesh_corr + g_baby_applied;  // Target compensation takes only applied babystep.

    // 1) Safety limit for maximum absolute total compensation
    if (total_comp > MC_ZCOMP_MAX_MM) {
        total_comp = MC_ZCOMP_MAX_MM;
        mc_dbg_603_ml_refused++;
    } else if (total_comp < -MC_ZCOMP_MAX_MM) {
        total_comp = -MC_ZCOMP_MAX_MM;
        mc_dbg_603_ml_refused++;
    }

    // 2) Safety limit for minimum physical Z
    if ((z_logical + total_comp) < MC_ZCOMP_MIN_PHYS_Z_MM) {
        total_comp = MC_ZCOMP_MIN_PHYS_Z_MM - z_logical;
        mc_dbg_603_ml_refused++;
    }

    return total_comp;
}

float mc_zcomp_applied() {
    return g_comp_applied;
}

void mc_zcomp_commit(float comp_val) {
    g_comp_applied = comp_val;
    mc_dbg_600_ml_corr_um = lroundf(g_comp_applied * 1000.0f);
}

void mc_zcomp_release() {
    if (std::abs(g_comp_applied) > 1.0e-5f) {
        const float current_z_log = mc_position_get(2U);
        const float phys_z = current_z_log + g_comp_applied;
        mc_position_set(2U, phys_z);
        g_comp_applied = 0.0f;
        mc_dbg_600_ml_corr_um = 0;
    }
}

float mc_zcomp_baby_get() {
    return g_baby_total;
}

bool mc_zcomp_baby_add(float delta_mm) {
    if (std::isnan(delta_mm)) {
        mc_dbg_616_bs_refused++;
        return false;
    }
    const float new_total = g_baby_total + delta_mm;
    if (std::abs(new_total) > MC_BABY_MAX_TOTAL_MM) {
        mc_dbg_616_bs_refused++;
        return false;
    }
    g_baby_total = new_total;

    const float spmm_z = mc_mode_spmm_get(2U);
    const int32_t delta_steps = lroundf(delta_mm * spmm_z);
    g_bs_pending_steps += delta_steps;

    mc_dbg_612_bs_total_um     = lroundf(g_baby_total * 1000.0f);
    mc_dbg_614_bs_pending_steps = g_bs_pending_steps;
    mc_dbg_615_bs_cmd_cnt++;
    return true;
}

void mc_zcomp_baby_reset() {
    g_baby_total       = 0.0f;
    g_baby_applied     = 0.0f;
    g_bs_pending_steps = 0;
    mc_dbg_612_bs_total_um     = 0;
    mc_dbg_613_bs_applied_um   = 0;
    mc_dbg_614_bs_pending_steps = 0;
}

bool mc_zcomp_baby_commit_to_probe() {
    if (std::abs(g_baby_total) < 1.0e-5f) {
        return true;
    }
    if (g_bs_pending_steps != 0) {
        // Pending babystep steps not executed yet; must be applied with a move first
        mc_dbg_616_bs_refused++;
        return false;
    }
    const float old_offset_z = mc_probe_offset_get(2U);
    const float new_offset_z = old_offset_z + g_baby_total;
    if (!mc_probe_offset_valid(2U, new_offset_z)) {
        mc_dbg_616_bs_refused++;
        return false;
    }
    (void)mc_probe_offset_set(2U, new_offset_z);

    // Update logical Z so physical position does not jump
    const float current_z_log = mc_position_get(2U);
    mc_position_set(2U, current_z_log + g_baby_total);

    g_comp_applied -= g_baby_applied;
    mc_dbg_600_ml_corr_um = lroundf(g_comp_applied * 1000.0f);

    mc_zcomp_baby_reset();
    mc_dbg_617_bs_commit_cnt++;
    return true;
}

int32_t mc_zcomp_baby_pending_steps() {
    return g_bs_pending_steps;
}

void mc_zcomp_baby_consume_steps(int32_t steps) {
    g_bs_pending_steps -= steps;
    const float spmm_z = mc_mode_spmm_get(2U);
    g_baby_applied += static_cast<float>(steps) / spmm_z;
    mc_dbg_613_bs_applied_um   = lroundf(g_baby_applied * 1000.0f);
    mc_dbg_614_bs_pending_steps = g_bs_pending_steps;
}

}  // namespace mc
