#include "soft_limits.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "homing.h"
#include "kinematics.h"

// Debug variables; viewed with Live Expressions in CubeIDE. Fixed index numbers.
// Unit for mm10 values: tenths of a millimeter (240 mm = 2400).
extern "C" {
volatile uint32_t mc_dbg_152_sl_enabled      = 0;  // Read-only: 1 = limits enabled, 0 = disabled
volatile uint32_t mc_dbg_153_sl_en_set       = 0;  // Write-only: 1 = enable, 2 = disable. Clears to 0 after execution. Other non-zero values rejected.
volatile uint32_t mc_dbg_154_sl_axis         = 0;  // Write-only: Selected axis for remaining variables (0 = X, 1 = Y, 2 = Z). Values > 2 rejected and previous axis preserved.
volatile int32_t  mc_dbg_155_sl_min_mm10     = 0;  // Read-only: Minimum for selected axis (tenths of mm)
volatile int32_t  mc_dbg_156_sl_max_mm10     = 0;  // Read-only: Maximum for selected axis (tenths of mm)
volatile int32_t  mc_dbg_157_sl_new_min_mm10 = 0;  // Write-only: New minimum (tenths of mm) applied via mc_dbg_159_sl_apply
volatile int32_t  mc_dbg_158_sl_new_max_mm10 = 0;  // Write-only: New maximum (tenths of mm) applied via mc_dbg_159_sl_apply
volatile uint32_t mc_dbg_159_sl_apply        = 0;  // Write-only: 1 = apply selected axis limits from mc_dbg_157 and mc_dbg_158. Clears to 0. Other non-zero values rejected.
volatile int32_t  mc_dbg_160_sl_chk_mm10     = 0;  // Write-only: Test target (tenths of mm) for selected axis
volatile uint32_t mc_dbg_161_sl_chk_go       = 0;  // Write-only: 1 = check mc_dbg_160 target for selected axis. Clears to 0. Other non-zero values rejected.
volatile uint32_t mc_dbg_162_sl_chk_result   = 0;  // Read-only: Result of last check. 0 = unchecked, 1 = allowed, 2 = rejected.
volatile uint32_t mc_dbg_163_sl_refused      = 0;  // Read-only: Total refusals (invalid writes and out-of-bounds targets)
volatile uint32_t mc_dbg_473_hsl_refused_cnt = 0;  // Read-only: Number of moves rejected due to out-of-bounds after homing (step 10.6)
volatile uint32_t mc_dbg_474_hsl_last_axis    = 0;  // Read-only: Axis of last rejection: 0=X, 1=Y, 2=Z, 3=G92 (step 10.6)
volatile uint32_t mc_dbg_563_cfg_soft_max_y_um = 0U; // Read-only: Upper limit of Y in micrometers
extern volatile uint32_t mc_dbg_661_kin_ws_force;
}

namespace mc {
namespace {

constexpr uint8_t kLimitedAxes = 3U;   // Only X, Y, and Z have limits

bool    g_enabled = true;
float   g_min[kLimitedAxes] = { kSoftLimitDefaultMinMm, kSoftLimitDefaultMinMm, kSoftLimitDefaultMinMm };
float   g_max[kLimitedAxes] = { kSoftLimitDefaultMaxXMm, kSoftLimitDefaultMaxYMm, kSoftLimitDefaultMaxZMm };
uint8_t g_sel = 0U;   // Selected axis for debug variables

// mm -> tenths of mm (rounded, signed)
int32_t to_mm10(float v) {
    const float t = v * 10.0f;
    return (t >= 0.0f) ? static_cast<int32_t>(t + 0.5f) : static_cast<int32_t>(t - 0.5f);
}

void refresh_debug() {
    mc_dbg_152_sl_enabled  = g_enabled ? 1U : 0U;
    mc_dbg_154_sl_axis     = g_sel;
    mc_dbg_155_sl_min_mm10 = to_mm10(g_min[g_sel]);
    mc_dbg_156_sl_max_mm10 = to_mm10(g_max[g_sel]);
}

}  // namespace

void mc_softlimit_init() {
    g_enabled = true;
    for (uint8_t i = 0U; i < kLimitedAxes; ++i) {
        g_min[i] = kSoftLimitDefaultMinMm;
    }
    g_max[0] = kSoftLimitDefaultMaxXMm;
    g_max[1] = kSoftLimitDefaultMaxYMm;
    g_max[2] = kSoftLimitDefaultMaxZMm;
    g_sel = 0U;
    mc_dbg_153_sl_en_set       = 0U;
    mc_dbg_157_sl_new_min_mm10 = 0;
    mc_dbg_158_sl_new_max_mm10 = 0;
    mc_dbg_159_sl_apply        = 0U;
    mc_dbg_160_sl_chk_mm10     = 0;
    mc_dbg_161_sl_chk_go       = 0U;
    mc_dbg_162_sl_chk_result   = 0U;
    mc_dbg_163_sl_refused      = 0U;
    refresh_debug();
}

void mc_softlimit_poll() {
    // 1) Axis selection
    const uint32_t axis_req = mc_dbg_154_sl_axis;
    if (axis_req != static_cast<uint32_t>(g_sel)) {
        if (axis_req < static_cast<uint32_t>(kLimitedAxes)) {
            g_sel = static_cast<uint8_t>(axis_req);
        } else {
            mc_softlimit_note_refused();
        }
    }

    // 2) Enable or disable
    const uint32_t en_req = mc_dbg_153_sl_en_set;
    if (en_req != 0U) {
        mc_dbg_153_sl_en_set = 0U;
        if (en_req == 1U) {
            mc_softlimit_enabled_set(true);
        } else if (en_req == 2U) {
            mc_softlimit_enabled_set(false);
        } else {
            mc_softlimit_note_refused();
        }
    }

    // 3) Apply new limits for selected axis
    const uint32_t apply_req = mc_dbg_159_sl_apply;
    if (apply_req != 0U) {
        mc_dbg_159_sl_apply = 0U;
        if (apply_req == 1U) {
            const float mn = static_cast<float>(mc_dbg_157_sl_new_min_mm10) / 10.0f;
            const float mx = static_cast<float>(mc_dbg_158_sl_new_max_mm10) / 10.0f;
            if (!mc_softlimit_set(g_sel, mn, mx)) {
                mc_softlimit_note_refused();
            }
        } else {
            mc_softlimit_note_refused();
        }
    }

    // 4) Test target check
    const uint32_t chk_req = mc_dbg_161_sl_chk_go;
    if (chk_req != 0U) {
        mc_dbg_161_sl_chk_go = 0U;
        if (chk_req == 1U) {
            const float target = static_cast<float>(mc_dbg_160_sl_chk_mm10) / 10.0f;
            if (mc_softlimit_allows(g_sel, target)) {
                mc_dbg_162_sl_chk_result = 1U;
            } else {
                mc_dbg_162_sl_chk_result = 2U;
                mc_softlimit_note_refused();
            }
        } else {
            mc_softlimit_note_refused();
        }
    }

    refresh_debug();
    mc_dbg_563_cfg_soft_max_y_um = static_cast<uint32_t>(g_max[1] * 1000.0f);
}

bool mc_softlimit_enabled_get() { return g_enabled; }

void mc_softlimit_enabled_set(bool enabled) {
    g_enabled = enabled;
    refresh_debug();
}

float mc_softlimit_min_get(uint8_t axis) {
    if (axis >= kLimitedAxes) { return 0.0f; }
    return g_min[axis];
}

float mc_softlimit_max_get(uint8_t axis) {
    if (axis >= kLimitedAxes) { return 0.0f; }
    return g_max[axis];
}

bool mc_softlimit_set(uint8_t axis, float min_mm, float max_mm) {
    if (axis >= kLimitedAxes) { return false; }
    // NaN is also rejected by these conditions
    if (!((min_mm >= -kModeMaxPositionMm) && (min_mm <= kModeMaxPositionMm))) { return false; }
    if (!((max_mm >= -kModeMaxPositionMm) && (max_mm <= kModeMaxPositionMm))) { return false; }
    if (!(min_mm < max_mm)) { return false; }
    g_min[axis] = min_mm;
    g_max[axis] = max_mm;
    refresh_debug();
    return true;
}

bool is_axis_active(uint8_t axis) {
    if (axis >= kLimitedAxes) { return false; }
    if ((mc_homing_homed_mask() & (1U << axis)) != 0U) {
        return true;
    }
    if (mc_kin_virtual_get() && (mc_dbg_661_kin_ws_force == 1U)) {
        return true;
    }
    return false;
}

bool mc_softlimit_allows(uint8_t axis, float target_mm) {
    if ((MC_CHECK_SOFT_LIMITS == 0) || !g_enabled) { return true; }
    if (axis >= kLimitedAxes) { return true; }   // E (and any other index) has no limits
    if (!is_axis_active(axis)) { return true; }
    // NaN evaluates to false in this condition and is rejected
    return (target_mm >= g_min[axis]) && (target_mm <= g_max[axis]);
}

bool mc_softlimit_allows_all(const float target_mm[4]) {
    for (uint8_t i = 0U; i < kLimitedAxes; ++i) {
        if (!mc_softlimit_allows(i, target_mm[i])) { return false; }
    }
    return true;
}

bool mc_softlimit_allows_point(const float cart[3]) {
    if ((MC_CHECK_SOFT_LIMITS == 0) || !g_enabled) { return true; }
    const Mechanism m = mc_kin_active();
    if (mc_kin_is_linear(m)) {
        return mc_softlimit_allows(0U, cart[0]) &&
               mc_softlimit_allows(1U, cart[1]) &&
               mc_softlimit_allows(2U, cart[2]);
    }
    if (!mc_softlimit_allows(2U, cart[2])) {
        return false;
    }
    if (is_axis_active(0U) && is_axis_active(1U)) {
        if (!mc_kin_area_allows_xy(m, cart[0], cart[1])) {
            return false;
        }
    }
    return true;
}

void mc_softlimit_note_refused() { mc_dbg_163_sl_refused = mc_dbg_163_sl_refused + 1U; }

void mc_softlimit_note_homed_refused(uint8_t axis) {
    mc_dbg_473_hsl_refused_cnt = mc_dbg_473_hsl_refused_cnt + 1U;
    mc_dbg_474_hsl_last_axis    = axis;
}

}  // namespace mc
