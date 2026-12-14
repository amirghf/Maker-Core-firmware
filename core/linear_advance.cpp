// Linear Advance implementation (step 14.1) + debug variables 580 to 586.
#include "linear_advance.h"
#include <cmath>

extern "C" {
volatile uint32_t mc_dbg_580_la_k_x1000    = 0;     // Read-only: K value times 1000 (ms)
volatile uint32_t mc_dbg_581_la_enable     = 1;     // Read-write: 1 = normal (default), 0 = temporarily disabled for test
volatile int32_t  mc_dbg_582_la_extra_acc  = 0;     // Read-only: acceleration phase extra of last covered block (E steps)
volatile int32_t  mc_dbg_583_la_extra_dec  = 0;     // Read-only: deceleration phase extra of last covered block (E steps)
volatile int32_t  mc_dbg_584_la_carry      = 0;     // Read-only: carry value (E steps)
volatile uint32_t mc_dbg_585_la_blocks     = 0;     // Read-only: number of blocks subject to Linear Advance
volatile uint32_t mc_dbg_586_la_clamp_cnt = 0;     // Read-only: count of extra clamp or removal occurrences
}

namespace mc {
namespace {

float    g_la_k             = MC_LA_K_DEFAULT;
uint32_t g_la_extra_emitted = 0U;

}  // namespace

void mc_la_init() {
    g_la_k             = MC_LA_K_DEFAULT;
    g_la_extra_emitted = 0U;
    mc_dbg_580_la_k_x1000    = 0U;
    mc_dbg_581_la_enable     = 1U;
    mc_dbg_582_la_extra_acc  = 0;
    mc_dbg_583_la_extra_dec  = 0;
    mc_dbg_584_la_carry      = 0;
    mc_dbg_585_la_blocks     = 0U;
    mc_dbg_586_la_clamp_cnt = 0U;
}

float mc_la_k_get() {
    return g_la_k;
}

bool mc_la_k_set(float k) {
    if (std::isnan(k) || (k < 0.0f) || (k > MC_LA_K_MAX)) {
        return false;
    }
    g_la_k = k;
    return true;
}

bool mc_la_enabled_get() {
    return (mc_dbg_581_la_enable != 0U);
}

void mc_la_enabled_set(bool enable) {
    mc_dbg_581_la_enable = enable ? 1U : 0U;
}

uint32_t mc_la_extra_emitted() {
    return g_la_extra_emitted;
}

void mc_la_note_extra_emitted(int32_t count) {
    if (count > 0) {
        g_la_extra_emitted += static_cast<uint32_t>(count);
    }
}

void mc_la_poll() {
    mc_dbg_580_la_k_x1000 = static_cast<uint32_t>(lroundf(g_la_k * 1000.0f));
}

}  // namespace mc
