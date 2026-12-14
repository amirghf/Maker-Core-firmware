// S-curve implementation (step 14.2) + debug variables 587 to 592.
#include "scurve.h"

extern "C" {
volatile uint32_t mc_dbg_587_sc_enable        = MC_SCURVE_DEFAULT; // Read-only: 1 = S-curve enabled
volatile uint32_t mc_dbg_588_sc_peak_acc_x10 = 0; // Read-only: Calculated peak acceleration (steps/s^2 * 10)
volatile uint32_t mc_dbg_589_sc_blocks       = 0; // Read-only: Number of blocks executed with S-curve
volatile uint32_t mc_dbg_590_sc_last_nacc    = 0; // Read-only: n_acc of last S-curve block
volatile uint32_t mc_dbg_591_sc_last_ndec    = 0; // Read-only: n_dec of last S-curve block
volatile uint32_t mc_dbg_592_sc_short_cnt   = 0; // Read-only: Number of blocks that remained trapezoidal because they were too short
}

namespace mc {
namespace {

bool g_scurve_enabled = (MC_SCURVE_DEFAULT != 0);

}  // namespace

void mc_scurve_init() {
    g_scurve_enabled = (MC_SCURVE_DEFAULT != 0);
    mc_dbg_587_sc_enable        = g_scurve_enabled ? 1U : 0U;
    mc_dbg_588_sc_peak_acc_x10 = 0U;
    mc_dbg_589_sc_blocks       = 0U;
    mc_dbg_590_sc_last_nacc    = 0U;
    mc_dbg_591_sc_last_ndec    = 0U;
    mc_dbg_592_sc_short_cnt   = 0U;
}

bool mc_scurve_enabled_get() {
    return g_scurve_enabled;
}

void mc_scurve_enabled_set(bool enable) {
    g_scurve_enabled = enable;
    mc_dbg_587_sc_enable = enable ? 1U : 0U;
}

void mc_scurve_poll() {
    mc_dbg_587_sc_enable = g_scurve_enabled ? 1U : 0U;
}

}  // namespace mc
