// Timer interrupt pulse generator implementation for single or multiple axes (steps 5.2, 5.4, 5.5 + phase 14).
// No ST headers included here.
#include "step_gen.h"
#include "hal_step_timer.h"
#include "hal_stepper.h"
#include "hal_time.h"
#include "hal_irq.h"
#include "planner.h"
#include "error.h"
#include "endstop.h"   // step 6.2
#include "linear_advance.h"  // step 14.1
#include "scurve.h"          // step 14.2
#include "input_shaper.h"    // step 14.4
#include "zcomp.h"           // steps 14.3 and 14.5
#include <cmath>
#include <cstdlib>

// Debug variables; viewed with Live Expressions in CubeIDE.
extern "C" {
volatile uint32_t mc_dbg_68_sg_start       = 0;
volatile uint32_t mc_dbg_69_sg_steps       = 0;
volatile uint32_t mc_dbg_70_sg_rate_hz     = 0;
volatile uint32_t mc_dbg_71_sg_stop        = 0;
volatile uint32_t mc_dbg_72_sg_new_rate    = 0;
volatile uint32_t mc_dbg_73_sg_state       = 0;
volatile uint32_t mc_dbg_74_sg_remaining   = 0;
volatile uint32_t mc_dbg_75_sg_emitted     = 0;
volatile uint32_t mc_dbg_76_sg_elapsed_ms  = 0;
volatile uint32_t mc_dbg_77_sg_isr_max_us  = 0;
volatile uint32_t mc_dbg_78_sg_refused     = 0;
volatile uint32_t mc_dbg_79_sg_actual_hz   = 0;

volatile uint32_t mc_dbg_95_ac_phase       = 0;
volatile uint32_t mc_dbg_96_ac_accel_steps = 0;
volatile uint32_t mc_dbg_97_ac_decel_steps = 0;
volatile uint32_t mc_dbg_98_ac_peak_hz     = 0;
volatile uint32_t mc_dbg_99_ac_cur_hz      = 0;

volatile uint32_t mc_dbg_106_mx_done_x     = 0;
volatile uint32_t mc_dbg_107_mx_done_y     = 0;
volatile uint32_t mc_dbg_108_mx_done_z     = 0;
volatile uint32_t mc_dbg_109_mx_done_e     = 0;
volatile uint32_t mc_dbg_110_mx_master     = 0;

volatile uint32_t mc_dbg_129_pl_hand_cnt   = 0;
volatile uint32_t mc_dbg_130_pl_hand_hz    = 0;
volatile uint32_t mc_dbg_131_pl_hand_sel_hz = 0;
volatile uint32_t mc_dbg_132_pl_starts     = 0;
volatile uint32_t mc_dbg_133_pl_load_max_us = 0;
volatile uint32_t mc_dbg_134_pl_total_ms   = 0;

extern volatile uint32_t mc_dbg_582_la_extra_acc;
extern volatile uint32_t mc_dbg_583_la_extra_dec;
extern volatile uint32_t mc_dbg_584_la_carry;
extern volatile uint32_t mc_dbg_585_la_blocks;
extern volatile uint32_t mc_dbg_586_la_clamp_cnt;

extern volatile uint32_t mc_dbg_588_sc_peak_acc_x10;
extern volatile uint32_t mc_dbg_589_sc_blocks;
extern volatile uint32_t mc_dbg_590_sc_last_nacc;
extern volatile uint32_t mc_dbg_591_sc_last_ndec;
extern volatile uint32_t mc_dbg_592_sc_short_cnt;

extern volatile uint32_t mc_dbg_604_is_state;
extern volatile uint32_t mc_dbg_608_is_queue_max;
extern volatile uint32_t mc_dbg_609_is_tail_cnt;
extern volatile uint32_t mc_dbg_610_is_overflow;

volatile uint32_t mc_dbg_675_es_watch_last  = 0;
volatile uint32_t mc_dbg_676_es_watch_stops = 0;
}

extern "C" {
extern volatile uint32_t mc_dbg_121_pl_sel;
extern volatile uint32_t mc_dbg_56_st_arm;
extern volatile uint32_t mc_dbg_57_st_axis;
extern volatile uint32_t mc_dbg_59_st_dir;
}

namespace mc {
namespace {

bool     volatile g_running     = false;
StepAxis volatile g_axis        = StepAxis::X;
uint32_t volatile g_remaining   = 0U;
uint32_t volatile g_total_steps = 0U;
uint32_t volatile g_start_ms    = 0U;

bool     volatile g_ramp       = false;
uint32_t volatile g_v0_sq      = 0U;
uint32_t volatile g_cruise_hz  = 0U;
uint32_t volatile g_start_hz   = 0U;
uint32_t volatile g_accel      = 0U;
uint32_t volatile g_acc_steps  = 0U;
uint32_t volatile g_dec_steps  = 0U;
uint32_t volatile g_cur_hz     = 0U;

bool     volatile g_multi        = false;
uint32_t volatile g_mx_steps[4]  = {0U, 0U, 0U, 0U};
uint32_t volatile g_mx_acc[4]    = {0U, 0U, 0U, 0U};
uint32_t volatile g_mx_emit[4]   = {0U, 0U, 0U, 0U};
uint8_t  volatile g_mx_master    = 0U;
uint32_t volatile g_mx_total     = 0U;

uint32_t volatile g_exit_sq      = 0U;
bool     volatile g_plan         = false;
bool     volatile g_plan_active  = false;
uint32_t volatile g_plan_done    = 0U;
int32_t  volatile g_fold[4]      = {0, 0, 0, 0};
bool     volatile g_cur_open     = false;
uint32_t volatile g_cur_dirs     = 0U;
uint32_t volatile g_hand_hz[8]   = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
uint32_t volatile g_plan_start_ms = 0U;

// Endstop pins watched by the running block (negative-moving axes by default, or the explicit watch mask of a WATCH_OVERRIDE block)
uint8_t  volatile g_neg_mask  = 0U;
uint8_t  volatile g_cur_flags = 0U;
uint32_t volatile g_eg_hits   = 0U;
uint8_t  volatile g_eg_last   = 0U;

// ----------------- Linear Advance state variables (step 14.1) -----------------
bool     volatile g_la_eligible      = false;
float    volatile g_la_a_cur         = 0.0f;
int32_t  volatile g_la_extra_acc     = 0;
int32_t  volatile g_la_extra_dec     = 0;
int32_t  volatile g_la_carry         = 0;
uint32_t volatile g_la_e_done       = 0U;     // Block E logical steps (without extra), for position
uint8_t  volatile g_la_phase        = 0xFFU;  // 0 = accel, 1 = cruise, 2 = decel, 0xFF = not started
uint32_t volatile g_la_phase_acc    = 0U;     // Physical E pulse accumulator in current phase
uint32_t volatile g_la_phase_len    = 1U;     // Current phase length (master axis steps)
uint32_t volatile g_la_phase_target = 0U;     // Physical E pulse target count in current phase

// ----------------- S-curve state variables (step 14.2) -----------------
bool     volatile g_sc_active = false;

// ----------------- Input Shaping state variables (step 14.4) -----------------
struct ShaperEntry {
    uint8_t  axis;
    bool     dir;
    uint32_t due_us;
};

ShaperEntry g_is_queue[MC_SHAPER_QUEUE_SIZE];  // Read and written in ISR only
uint8_t     volatile g_is_head  = 0U;
uint8_t     volatile g_is_tail  = 0U;
uint8_t     volatile g_is_count = 0U;

uint32_t volatile g_is_acc_a1[2]     = {0U, 0U};
uint32_t volatile g_is_acc_a2[2]     = {0U, 0U};
bool     volatile g_is_tail_mode     = false;
bool     volatile g_is_block_eligible = false;

uint8_t make_neg_mask(uint32_t sx, uint32_t sy, uint32_t sz, uint8_t dirs) {
    uint8_t m = 0U;
    if ((sx != 0U) && ((dirs & 0x1U) == 0U)) { m = static_cast<uint8_t>(m | 0x1U); }
    if ((sy != 0U) && ((dirs & 0x2U) == 0U)) { m = static_cast<uint8_t>(m | 0x2U); }
    if ((sz != 0U) && ((dirs & 0x4U) == 0U)) { m = static_cast<uint8_t>(m | 0x4U); }
    return m;
}

uint8_t endstop_hit_now() {
    uint8_t hit = 0U;
    const uint8_t neg = g_neg_mask;
    for (uint8_t i = 0U; i < 3U; ++i) {
        if ((((neg >> i) & 1U) != 0U) && mc_endstop_triggered(i)) {
            hit = static_cast<uint8_t>(hit | (1U << i));
        }
    }
    return hit;
}

uint32_t isqrt_u32(uint32_t x) {
    uint32_t res = 0U;
    uint32_t bit = 1UL << 30;
    while (bit > x) {
        bit >>= 2;
    }
    while (bit != 0U) {
        if (x >= res + bit) {
            x   -= res + bit;
            res  = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

void clear_shaper_queue() {
    if (g_is_count > 0U) {
        mc_dbg_610_is_overflow += g_is_count;
        g_is_head  = 0U;
        g_is_tail  = 0U;
        g_is_count = 0U;
    }
    g_is_acc_a1[0] = 0U; g_is_acc_a1[1] = 0U;
    g_is_acc_a2[0] = 0U; g_is_acc_a2[1] = 0U;
    g_is_tail_mode = false;
    mc_dbg_604_is_state = mc_shaper_enabled_get() ? 1U : 0U;
}

void ramp_next_rate() {
    const uint32_t k = g_total_steps - g_remaining;
    uint32_t rate;
    uint32_t phase;

    if (g_sc_active && (g_acc_steps >= MC_SCURVE_MIN_STEPS) && (g_dec_steps >= MC_SCURVE_MIN_STEPS)) {
        // Actual peak rate: lower than requested rate in short (triangular) blocks
        uint32_t v_peak = isqrt_u32(g_v0_sq + 2U * g_accel * g_acc_steps);
        if (v_peak > g_cruise_hz) { v_peak = g_cruise_hz; }

        if (k < g_acc_steps) {
            const uint32_t u = (k << 15U) / g_acc_steps;
            const uint32_t u2 = (u * u) >> 15U;
            const uint32_t u3 = (u2 * u) >> 15U;
            int32_t s = static_cast<int32_t>(3U * u2) - static_cast<int32_t>(2U * u3);
            if (s < 0) { s = 0; }
            if (s > 32768) { s = 32768; }
            const uint32_t v_in = isqrt_u32(g_v0_sq);
            const uint32_t v_pk = v_peak;
            rate = v_in + static_cast<uint32_t>((static_cast<int64_t>(v_pk - v_in) * s) >> 15U);
            phase = 1U;
        } else if (g_remaining <= g_dec_steps) {
            const uint32_t k_dec = g_dec_steps - g_remaining;
            const uint32_t u = (k_dec << 15U) / g_dec_steps;
            const uint32_t u2 = (u * u) >> 15U;
            const uint32_t u3 = (u2 * u) >> 15U;
            int32_t s = static_cast<int32_t>(3U * u2) - static_cast<int32_t>(2U * u3);
            if (s < 0) { s = 0; }
            if (s > 32768) { s = 32768; }
            const uint32_t v_out = isqrt_u32(g_exit_sq);
            uint32_t v_pk = isqrt_u32(g_exit_sq + 2U * g_accel * g_dec_steps);
            if (v_pk > g_cruise_hz) { v_pk = g_cruise_hz; }
            rate = v_pk - static_cast<uint32_t>((static_cast<int64_t>(v_pk - v_out) * s) >> 15U);
            phase = 3U;
        } else {
            rate  = v_peak;
            phase = 2U;
        }
    } else {
        if (k < g_acc_steps) {
            rate  = isqrt_u32(g_v0_sq + 2U * g_accel * k);
            phase = 1U;
        } else if (g_remaining <= g_dec_steps) {
            rate  = isqrt_u32(g_exit_sq + 2U * g_accel * (g_remaining - 1U));
            phase = 3U;
        } else {
            rate  = g_cruise_hz;
            phase = 2U;
        }
    }

    if (rate < g_start_hz)  { rate = g_start_hz; }
    if (rate > g_cruise_hz) { rate = g_cruise_hz; }
    if (rate != g_cur_hz) {
        mc_steptimer_set_rate(rate);
        g_cur_hz = rate;
        mc_dbg_99_ac_cur_hz = rate;
        if (rate > mc_dbg_98_ac_peak_hz) {
            mc_dbg_98_ac_peak_hz = rate;
        }
    }
    mc_dbg_95_ac_phase = phase;
}

bool mx_all_enabled() {
    for (uint8_t i = 0U; i < 4U; ++i) {
        if ((g_mx_steps[i] != 0U) && !mc_stepper_is_enabled(static_cast<StepAxis>(i))) {
            return false;
        }
    }
    return true;
}

void emit_axis_pulse(uint8_t axis) {
    if ((axis <= 1U) && g_is_block_eligible && (mc_shaper_freq_get(axis) > 0.0f)) {
        const uint32_t a1 = mc_shaper_a1_q16(axis);
        const uint32_t a2 = mc_shaper_a2_q16(axis);
        const bool fwd = ((g_cur_dirs >> axis) & 1U) != 0U;

        g_is_acc_a1[axis] += a1;
        if (g_is_acc_a1[axis] >= 65536U) {
            g_is_acc_a1[axis] -= 65536U;
            mc_stepper_pulse(static_cast<StepAxis>(axis));
        }

        g_is_acc_a2[axis] += a2;
        if (g_is_acc_a2[axis] >= 65536U) {
            g_is_acc_a2[axis] -= 65536U;
            if (g_is_count >= MC_SHAPER_QUEUE_SIZE) {
                mc_stepper_pulse(static_cast<StepAxis>(axis));
                mc_dbg_610_is_overflow++;
            } else {
                const uint32_t delay_us = mc_shaper_delay_us(axis);
                const uint32_t due_us   = mc_micros() + delay_us;
                g_is_queue[g_is_head]   = ShaperEntry{ axis, fwd, due_us };
                g_is_head               = static_cast<uint8_t>((g_is_head + 1U) % MC_SHAPER_QUEUE_SIZE);
                g_is_count++;
                if (g_is_count > mc_dbg_608_is_queue_max) {
                    mc_dbg_608_is_queue_max = g_is_count;
                }
            }
        }
    } else {
        mc_stepper_pulse(static_cast<StepAxis>(axis));
    }
}

void mx_pulse_all() {
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (g_mx_steps[i] == 0U) {
            continue;
        }

        if ((i == 3U) && g_la_eligible) {
            // Block E logical steps (without extra), for position
            g_mx_acc[3] += g_mx_steps[3];
            if (g_mx_acc[3] >= g_mx_total) {
                g_mx_acc[3] -= g_mx_total;
                g_la_e_done += 1U;
            }

            const uint32_t k = g_total_steps - g_remaining;
            const uint8_t phase = (k < g_acc_steps) ? 0U : ((g_remaining <= g_dec_steps) ? 2U : 1U);

            // Only when entering new phase: phase pulse target computed and carry applied once
            if (phase != g_la_phase) {
                g_la_phase = phase;
                const uint32_t base_acc = static_cast<uint32_t>((static_cast<uint64_t>(g_mx_steps[3]) * g_acc_steps) / g_total_steps);
                const uint32_t base_dec = static_cast<uint32_t>((static_cast<uint64_t>(g_mx_steps[3]) * g_dec_steps) / g_total_steps);

                uint32_t len   = 1U;
                uint32_t base  = 0U;
                int32_t  extra = 0;
                if (phase == 0U) {
                    len   = g_acc_steps;
                    base  = base_acc;
                    extra = g_la_extra_acc;
                } else if (phase == 2U) {
                    len   = g_dec_steps;
                    base  = base_dec;
                    extra = g_la_extra_dec;
                } else {
                    len  = g_total_steps - g_acc_steps - g_dec_steps;
                    base = (g_mx_steps[3] >= (base_acc + base_dec)) ? (g_mx_steps[3] - base_acc - base_dec) : 0U;
                }
                if (len == 0U) { len = 1U; }

                const int32_t raw = static_cast<int32_t>(base) + extra + g_la_carry;
                int32_t target = raw;
                if (target < 0) { target = 0; }
                if (target > static_cast<int32_t>(len)) { target = static_cast<int32_t>(len); }
                g_la_carry = raw - target;
                mc_dbg_584_la_carry = g_la_carry;

                g_la_phase_len    = len;
                g_la_phase_target = static_cast<uint32_t>(target);
                g_la_phase_acc    = len / 2U;
            }

            g_la_phase_acc += g_la_phase_target;
            if (g_la_phase_acc >= g_la_phase_len) {
                g_la_phase_acc -= g_la_phase_len;
                emit_axis_pulse(3U);
                g_mx_emit[3] += 1U;
            }
            continue;
        }

        if (i == g_mx_master) {
            emit_axis_pulse(i);
            g_mx_emit[i] += 1U;
            continue;
        }
        g_mx_acc[i] += g_mx_steps[i];
        if (g_mx_acc[i] >= g_mx_total) {
            g_mx_acc[i] -= g_mx_total;
            emit_axis_pulse(i);
            g_mx_emit[i] += 1U;
        }
    }
}

void plan_fold_current() {
    if (!g_cur_open) {
        return;
    }
    for (uint8_t i = 0U; i < 4U; ++i) {
        int32_t e = static_cast<int32_t>(g_mx_emit[i]);
        if ((i == 3U) && g_la_eligible) {
            e = static_cast<int32_t>(g_la_e_done);
        }
        g_fold[i] += (((g_cur_dirs >> i) & 1U) != 0U) ? e : -e;
    }
    g_cur_open = false;
    g_la_e_done = 0U;
}

void plan_end_flags() {
    g_plan        = false;
    g_plan_active = false;
}

void plan_apply(const PlanExec& p) {
    for (uint8_t i = 0U; i < 4U; ++i) {
        g_mx_steps[i] = p.steps[i];
        g_mx_acc[i]   = p.total / 2U;
        g_mx_emit[i]  = 0U;
        if (p.steps[i] != 0U) {
            mc_stepper_set_dir(static_cast<StepAxis>(i), ((p.dir_mask >> i) & 1U) != 0U);
        }
    }
    g_cur_dirs    = p.dir_mask;
    g_cur_flags   = p.flags;
    if ((p.flags & kMotionBlockFlagWatchOverride) != 0U) {
        g_neg_mask = p.watch_mask & 0x07U;
        mc_dbg_675_es_watch_last = p.watch_mask & 0x07U;
    } else {
        g_neg_mask = make_neg_mask(p.steps[0], p.steps[1], p.steps[2], p.dir_mask);
    }
    g_cur_open    = true;
    g_mx_master   = p.master;
    g_mx_total    = p.total;
    g_axis        = static_cast<StepAxis>(p.master);
    g_remaining   = p.total;
    g_total_steps = p.total;
    g_v0_sq       = p.entry_sq;
    g_exit_sq     = p.exit_sq;
    g_cruise_hz   = p.nominal_hz;
    g_accel       = p.accel;
    g_acc_steps   = p.n_acc;
    g_dec_steps   = p.n_dec;

    // 1) Linear Advance pre-computation (step 14.1)
    g_la_eligible = ((p.flags & 0x01U) != 0U) &&
                    ((p.steps[0] != 0U) || (p.steps[1] != 0U) || (p.steps[2] != 0U)) &&
                    (p.steps[3] > 0U) &&
                    (((p.dir_mask & 0x08U) != 0U)) &&
                    (p.master != 3U) &&
                    mc_la_enabled_get() &&
                    (mc_la_k_get() > 0.0f);
    g_la_e_done       = 0U;
    g_la_phase        = 0xFFU;
    g_la_phase_acc    = 0U;
    g_la_phase_target = 0U;

    if (g_la_eligible) {
        const float k_la = mc_la_k_get();
        const float r_la = static_cast<float>(p.steps[3]) / static_cast<float>(p.total);
        const float v_out = sqrtf(static_cast<float>(p.exit_sq));
        float v_pk = sqrtf(static_cast<float>(p.entry_sq + (2U * p.accel * p.n_acc)));
        if (v_pk > static_cast<float>(p.nominal_hz)) { v_pk = static_cast<float>(p.nominal_hz); }

        const float a_pk  = k_la * v_pk * r_la;
        const float a_out = k_la * v_out * r_la;

        int32_t extra_acc = lroundf(a_pk - g_la_a_cur);
        int32_t extra_dec = lroundf(a_out - a_pk);

        const int32_t max_extra = static_cast<int32_t>(MC_LA_MAX_EXTRA_STEPS);
        if (std::abs(extra_acc) > max_extra) {
            extra_acc = (extra_acc > 0) ? max_extra : -max_extra;
            mc_dbg_586_la_clamp_cnt++;
        }
        if (std::abs(extra_dec) > max_extra) {
            extra_dec = (extra_dec > 0) ? max_extra : -max_extra;
            mc_dbg_586_la_clamp_cnt++;
        }

        g_la_a_cur     = a_out;
        g_la_extra_acc = extra_acc;
        g_la_extra_dec = extra_dec;
        mc_dbg_582_la_extra_acc = extra_acc;
        mc_dbg_583_la_extra_dec = extra_dec;
        mc_dbg_585_la_blocks++;
    } else {
        g_la_a_cur     = 0.0f;
        g_la_extra_acc = 0;
        g_la_extra_dec = 0;
        g_la_carry     = 0;
        mc_dbg_586_la_clamp_cnt++;
        mc_dbg_582_la_extra_acc = 0;
        mc_dbg_583_la_extra_dec = 0;
    }

    // 2) S-curve pre-computation (step 14.2)
    const bool sc_flag = ((p.flags & 0x02U) != 0U);
    if (sc_flag && mc_scurve_enabled_get() && (p.n_acc >= MC_SCURVE_MIN_STEPS)) {
        g_sc_active = true;
        mc_dbg_589_sc_blocks++;
        mc_dbg_590_sc_last_nacc = p.n_acc;
        mc_dbg_591_sc_last_ndec = p.n_dec;

        const float v_in_hz = sqrtf(static_cast<float>(p.entry_sq));
        const float v_pk_hz = sqrtf(static_cast<float>(p.entry_sq + (2U * p.accel * p.n_acc)));
        const float t_acc   = (p.n_acc > 0U && p.accel > 0U) ? (static_cast<float>(p.n_acc) / (0.5f * (v_in_hz + v_pk_hz))) : 0.0f;
        const float peak_acc_sps2 = (t_acc > 0.0f) ? (1.5f * (v_pk_hz - v_in_hz) / t_acc) : 0.0f;
        mc_dbg_588_sc_peak_acc_x10 = static_cast<uint32_t>(lroundf(peak_acc_sps2 * 10.0f));
    } else {
        g_sc_active = false;
        if (sc_flag && mc_scurve_enabled_get()) {
            mc_dbg_592_sc_short_cnt++;
        }
    }

    // 3) Input shaping pre-computation (step 14.4)
    g_is_block_eligible = ((p.flags & 0x04U) != 0U) && mc_shaper_enabled_get();
    if (g_is_block_eligible) {
        mc_dbg_604_is_state = 2U;
    }

    const uint32_t e_hz = isqrt_u32(p.entry_sq);
    const uint32_t x_hz = isqrt_u32(p.exit_sq);
    uint32_t lo = (e_hz < x_hz) ? e_hz : x_hz;
    if (lo < kStepTimerMinHz) { lo = kStepTimerMinHz; }
    g_start_hz    = lo;
    g_cur_hz      = (e_hz < kStepTimerMinHz) ? kStepTimerMinHz : e_hz;
    if (g_cur_hz > p.nominal_hz) { g_cur_hz = p.nominal_hz; }
    g_ramp        = true;
    g_multi       = true;
    g_start_ms    = mc_millis();
    mc_dbg_110_mx_master     = p.master;
    mc_dbg_96_ac_accel_steps = p.n_acc;
    mc_dbg_97_ac_decel_steps = p.n_dec;
    mc_dbg_98_ac_peak_hz     = g_cur_hz;
    mc_dbg_99_ac_cur_hz      = g_cur_hz;
    mc_dbg_95_ac_phase       = (p.n_acc > 0U) ? 1U : 2U;
    mc_dbg_74_sg_remaining   = p.total;
}

void stepgen_isr_callback() {
    const uint32_t t0 = mc_micros();

    // Emit delayed Input shaping pulses whose time has arrived (step 14.4)
    if (mc_shaper_enabled_get()) {
        const uint32_t now_us = mc_micros();
        while ((g_is_count > 0U) && (static_cast<int32_t>(now_us - g_is_queue[g_is_tail].due_us) >= 0)) {
            const ShaperEntry entry = g_is_queue[g_is_tail];
            g_is_tail = static_cast<uint8_t>((g_is_tail + 1U) % MC_SHAPER_QUEUE_SIZE);
            g_is_count--;

            const StepAxis axis = static_cast<StepAxis>(entry.axis);
            const bool current_dir = ((g_cur_dirs >> entry.axis) & 1U) != 0U;
            if (current_dir != entry.dir) {
                mc_stepper_set_dir(axis, entry.dir);
                // Short delay for driver DIR to STEP setup time (at least 1 us, step 14.4)
                const uint32_t t_dir = mc_micros();
                while ((mc_micros() - t_dir) < 2U) { }
            }
            mc_stepper_pulse(axis);
            if (current_dir != entry.dir) {
                mc_stepper_set_dir(axis, current_dir);
            }
        }
    }

    // Input shaping final flush mode (Tail)
    if (g_is_tail_mode) {
        if (g_is_count == 0U) {
            for (uint8_t a = 0U; a < 2U; ++a) {
                if (g_is_acc_a1[a] >= 32768U) {
                    mc_stepper_pulse(static_cast<StepAxis>(a));
                    g_is_acc_a1[a] = 0U;
                }
                if (g_is_acc_a2[a] >= 32768U) {
                    mc_stepper_pulse(static_cast<StepAxis>(a));
                    g_is_acc_a2[a] = 0U;
                }
            }
            mc_dbg_609_is_tail_cnt++;
            g_is_tail_mode = false;
            mc_dbg_604_is_state = mc_shaper_enabled_get() ? 1U : 0U;
            mc_steptimer_stop();
            g_running = false;
        }
        return;
    }

    if (!g_running) {
        mc_steptimer_stop();
        return;
    }

    if (mc_is_killed()) {
        mc_steptimer_stop();
        g_running = false;
        g_ramp = false;
        g_multi = false;
        plan_fold_current();
        plan_end_flags();
        clear_shaper_queue();
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 4U;
        return;
    }

    const bool drivers_ok = g_multi ? mx_all_enabled() : mc_stepper_is_enabled(g_axis);
    if (!drivers_ok) {
        mc_steptimer_stop();
        g_running = false;
        g_ramp = false;
        g_multi = false;
        plan_fold_current();
        plan_end_flags();
        clear_shaper_queue();
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 3U;
        return;
    }

    const uint8_t es_hit = endstop_hit_now();
    if (es_hit != 0U) {
        if ((g_cur_flags & kMotionBlockFlagWatchOverride) != 0U) {
            mc_dbg_676_es_watch_stops = mc_dbg_676_es_watch_stops + 1U;
        }
        mc_steptimer_stop();
        g_running = false;
        g_ramp = false;
        g_multi = false;
        plan_fold_current();
        plan_end_flags();
        clear_shaper_queue();
        g_eg_last = es_hit;
        g_eg_hits += 1U;
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 6U;
        mc_dbg_74_sg_remaining = g_remaining;
        return;
    }

    if (g_multi) {
        mx_pulse_all();
    } else {
        emit_axis_pulse(static_cast<uint8_t>(g_axis));
    }
    g_remaining -= 1U;
    mc_dbg_75_sg_emitted += 1U;

    if (g_remaining == 0U) {
        const uint32_t elapsed = mc_millis() - g_start_ms;
        PlanExec nxt;
        bool have_next = false;
        if (g_plan) {
            plan_fold_current();
            g_plan_done += 1U;
            have_next = mc_plan_isr_take(nxt);
        }
        if (have_next) {
            const uint32_t l0 = mc_micros();
            plan_apply(nxt);
            mc_steptimer_set_rate(g_cur_hz);
            const uint32_t idx = mc_dbg_129_pl_hand_cnt;
            if (idx < 8U) {
                g_hand_hz[idx] = g_cur_hz;
            }
            mc_dbg_129_pl_hand_cnt = idx + 1U;
            mc_dbg_130_pl_hand_hz  = g_cur_hz;
            const uint32_t load_us = mc_micros() - l0;
            if (load_us > mc_dbg_133_pl_load_max_us) {
                mc_dbg_133_pl_load_max_us = load_us;
            }
        } else {
            if (g_is_count > 0U) {
                // Start Input shaping final flush phase (Tail)
                g_is_tail_mode = true;
                mc_dbg_604_is_state = 3U;
                mc_steptimer_set_rate(MC_SHAPER_TAIL_HZ);
                g_running = true;
                return;
            }

            mc_steptimer_stop();
            g_running = false;
            g_ramp = false;
            g_multi = false;
            mc_dbg_604_is_state = mc_shaper_enabled_get() ? 1U : 0U;
            if (g_plan) {
                plan_end_flags();
                mc_dbg_134_pl_total_ms = mc_millis() - g_plan_start_ms;
            }
            mc_dbg_95_ac_phase = 0U;
            mc_dbg_76_sg_elapsed_ms = elapsed;
            if (elapsed != 0U) {
                mc_dbg_79_sg_actual_hz = (g_total_steps * 1000U) / elapsed;
            } else {
                mc_dbg_79_sg_actual_hz = 0U;
            }
            mc_dbg_73_sg_state = 2U;
        }
    } else if (g_ramp) {
        ramp_next_rate();
    }

    mc_dbg_74_sg_remaining = g_remaining;
    const uint32_t isr_us = mc_micros() - t0;
    if (isr_us > mc_dbg_77_sg_isr_max_us) {
        mc_dbg_77_sg_isr_max_us = isr_us;
    }
}

}  // namespace

void mc_stepgen_init() {
    mc_steptimer_set_callback(stepgen_isr_callback);
    g_running     = false;
    g_axis        = StepAxis::X;
    g_remaining   = 0U;
    g_total_steps = 0U;
    g_start_ms    = 0U;

    g_ramp = false;
    mc_dbg_95_ac_phase       = 0U;
    mc_dbg_96_ac_accel_steps = 0U;
    mc_dbg_97_ac_decel_steps = 0U;
    mc_dbg_98_ac_peak_hz     = 0U;
    mc_dbg_99_ac_cur_hz      = 0U;

    g_multi     = false;
    g_mx_master = 0U;
    g_mx_total  = 0U;
    for (uint8_t i = 0U; i < 4U; ++i) {
        g_mx_steps[i] = 0U;
        g_mx_acc[i]   = 0U;
        g_mx_emit[i]  = 0U;
    }
    mc_dbg_106_mx_done_x = 0U;
    mc_dbg_107_mx_done_y = 0U;
    mc_dbg_108_mx_done_z = 0U;
    mc_dbg_109_mx_done_e = 0U;
    mc_dbg_110_mx_master = 0U;

    g_exit_sq       = 0U;
    g_plan          = false;
    g_plan_active   = false;
    g_plan_done     = 0U;
    g_cur_open      = false;
    g_cur_dirs      = 0U;
    g_plan_start_ms = 0U;
    g_neg_mask      = 0U;
    g_eg_hits       = 0U;
    g_eg_last       = 0U;
    for (uint8_t i = 0U; i < 4U; ++i) { g_fold[i] = 0; }
    for (uint8_t i = 0U; i < 8U; ++i) { g_hand_hz[i] = 0U; }

    g_la_eligible      = false;
    g_la_a_cur         = 0.0f;
    g_la_extra_acc     = 0;
    g_la_extra_dec     = 0;
    g_la_carry         = 0;
    g_la_e_done        = 0U;
    g_la_phase         = 0xFFU;
    g_la_phase_acc     = 0U;
    g_la_phase_len     = 1U;
    g_la_phase_target  = 0U;
    g_sc_active        = false;

    clear_shaper_queue();

    mc_dbg_129_pl_hand_cnt    = 0U;
    mc_dbg_130_pl_hand_hz     = 0U;
    mc_dbg_131_pl_hand_sel_hz = 0U;
    mc_dbg_132_pl_starts      = 0U;
    mc_dbg_133_pl_load_max_us = 0U;
    mc_dbg_134_pl_total_ms    = 0U;

    mc_dbg_68_sg_start      = 0U;
    mc_dbg_69_sg_steps      = 0U;
    mc_dbg_70_sg_rate_hz    = 0U;
    mc_dbg_71_sg_stop       = 0U;
    mc_dbg_72_sg_new_rate   = 0U;
    mc_dbg_73_sg_state      = 0U;
    mc_dbg_74_sg_remaining  = 0U;
    mc_dbg_75_sg_emitted    = 0U;
    mc_dbg_76_sg_elapsed_ms = 0U;
    mc_dbg_77_sg_isr_max_us = 0U;
    mc_dbg_78_sg_refused    = 0U;
    mc_dbg_79_sg_actual_hz  = 0U;
}

bool mc_stepgen_start(StepAxis axis, bool forward, uint32_t steps, uint32_t rate_hz) {
    const bool valid_axis = (static_cast<uint8_t>(axis) < static_cast<uint8_t>(StepAxis::Count));
    if (mc_is_killed() || !valid_axis || (steps == 0U) ||
        (rate_hz < kStepTimerMinHz) || (rate_hz > kStepTimerMaxHz) || g_running) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }

    if (!mc_stepper_is_enabled(axis)) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }

    mc_stepper_set_dir(axis, forward);
    g_neg_mask = ((!forward) && (static_cast<uint8_t>(axis) < 3U))
                     ? static_cast<uint8_t>(1U << static_cast<uint8_t>(axis)) : 0U;

    g_axis        = axis;
    g_remaining   = steps;
    g_total_steps = steps;
    g_start_ms    = mc_millis();
    g_ramp        = false;
    g_multi       = false;
    g_plan        = false;
    g_running     = true;
    mc_dbg_73_sg_state     = 1U;
    mc_dbg_74_sg_remaining = steps;

    if (!mc_steptimer_start(rate_hz)) {
        g_running = false;
        mc_dbg_73_sg_state = 0U;
        mc_dbg_78_sg_refused += 1U;
        return false;
    }

    return true;
}

bool mc_stepgen_start_ramp(StepAxis axis, bool forward, uint32_t steps,
                           uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2) {
    const bool valid_axis = (static_cast<uint8_t>(axis) < static_cast<uint8_t>(StepAxis::Count));
    if (mc_is_killed() || !valid_axis || (steps == 0U) ||
        (start_hz < kStepTimerMinHz) || (cruise_hz > kStepTimerMaxHz) || (start_hz > cruise_hz) ||
        (accel_sps2 < kStepAccelMin) || (accel_sps2 > kStepAccelMax) || g_running) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }

    if (!mc_stepper_is_enabled(axis)) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }

    const uint32_t n_acc = ((cruise_hz * cruise_hz) - (start_hz * start_hz)) / (2U * accel_sps2);
    uint32_t acc_steps = n_acc;
    uint32_t dec_steps = n_acc;
    if ((2U * n_acc) > steps) {
        acc_steps = steps / 2U;
        dec_steps = steps - acc_steps;
    }

    mc_stepper_set_dir(axis, forward);
    g_neg_mask = ((!forward) && (static_cast<uint8_t>(axis) < 3U))
                     ? static_cast<uint8_t>(1U << static_cast<uint8_t>(axis)) : 0U;

    g_axis        = axis;
    g_remaining   = steps;
    g_total_steps = steps;
    g_start_hz    = start_hz;
    g_cruise_hz   = cruise_hz;
    g_accel       = accel_sps2;
    g_v0_sq       = start_hz * start_hz;
    g_exit_sq     = g_v0_sq;
    g_acc_steps   = acc_steps;
    g_dec_steps   = dec_steps;
    g_cur_hz      = start_hz;
    g_start_ms    = mc_millis();
    g_ramp        = true;
    g_multi       = false;
    g_plan        = false;
    g_running     = true;

    mc_dbg_96_ac_accel_steps = acc_steps;
    mc_dbg_97_ac_decel_steps = dec_steps;
    mc_dbg_98_ac_peak_hz     = start_hz;
    mc_dbg_99_ac_cur_hz      = start_hz;
    mc_dbg_95_ac_phase       = (acc_steps > 0U) ? 1U : 2U;
    mc_dbg_73_sg_state       = 1U;
    mc_dbg_74_sg_remaining   = steps;

    if (!mc_steptimer_start(start_hz)) {
        g_running = false;
        g_ramp = false;
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 0U;
        mc_dbg_78_sg_refused += 1U;
        return false;
    }

    return true;
}

bool mc_stepgen_start_multi(const uint32_t* steps, uint8_t dir_mask,
                            uint32_t start_hz, uint32_t cruise_hz, uint32_t accel_sps2) {
    uint8_t master = 0U;
    for (uint8_t i = 1U; i < 4U; ++i) {
        if (steps[i] > steps[master]) {
            master = i;
        }
    }
    const uint32_t total = steps[master];

    if (mc_is_killed() || (total == 0U) ||
        (start_hz < kStepTimerMinHz) || (cruise_hz > kStepTimerMaxHz) || (start_hz > cruise_hz) ||
        (accel_sps2 < kStepAccelMin) || (accel_sps2 > kStepAccelMax) || g_running) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }

    for (uint8_t i = 0U; i < 4U; ++i) {
        if ((steps[i] != 0U) && !mc_stepper_is_enabled(static_cast<StepAxis>(i))) {
            mc_dbg_78_sg_refused += 1U;
            mc_dbg_73_sg_state = 5U;
            return false;
        }
    }

    const uint32_t n_acc = ((cruise_hz * cruise_hz) - (start_hz * start_hz)) / (2U * accel_sps2);
    uint32_t acc_steps = n_acc;
    uint32_t dec_steps = n_acc;
    if ((2U * n_acc) > total) {
        acc_steps = total / 2U;
        dec_steps = total - acc_steps;
    }

    for (uint8_t i = 0U; i < 4U; ++i) {
        g_mx_steps[i] = steps[i];
        g_mx_acc[i]   = total / 2U;
        g_mx_emit[i]  = 0U;
        if (steps[i] != 0U) {
            mc_stepper_set_dir(static_cast<StepAxis>(i), ((dir_mask >> i) & 1U) != 0U);
        }
    }
    g_mx_master = master;
    g_mx_total  = total;
    g_neg_mask  = make_neg_mask(steps[0], steps[1], steps[2], dir_mask);

    g_axis        = static_cast<StepAxis>(master);
    g_remaining   = total;
    g_total_steps = total;
    g_start_hz    = start_hz;
    g_cruise_hz   = cruise_hz;
    g_accel       = accel_sps2;
    g_v0_sq       = start_hz * start_hz;
    g_exit_sq     = g_v0_sq;
    g_acc_steps   = acc_steps;
    g_dec_steps   = dec_steps;
    g_cur_hz      = start_hz;
    g_start_ms    = mc_millis();
    g_ramp        = true;
    g_multi       = true;
    g_plan        = false;
    g_cur_open    = false;
    g_running     = true;

    mc_dbg_110_mx_master     = master;
    mc_dbg_96_ac_accel_steps = acc_steps;
    mc_dbg_97_ac_decel_steps = dec_steps;
    mc_dbg_98_ac_peak_hz     = start_hz;
    mc_dbg_99_ac_cur_hz      = start_hz;
    mc_dbg_95_ac_phase       = (acc_steps > 0U) ? 1U : 2U;
    mc_dbg_73_sg_state       = 1U;
    mc_dbg_74_sg_remaining   = total;

    if (!mc_steptimer_start(start_hz)) {
        g_running = false;
        g_ramp = false;
        g_multi = false;
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 0U;
        mc_dbg_78_sg_refused += 1U;
        return false;
    }

    return true;
}

uint32_t mc_stepgen_axis_emitted(StepAxis axis) {
    const uint8_t idx = static_cast<uint8_t>(axis);
    if (idx >= 4U) {
        return 0U;
    }
    if (idx == 3U && g_la_eligible) {
        return g_la_e_done;
    }
    return g_mx_emit[idx];
}

bool mc_stepgen_plan_start() {
    if (mc_is_killed() || g_running) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }
    PlanExec first;
    if (!mc_plan_isr_take(first)) {
        mc_dbg_78_sg_refused += 1U;
        mc_dbg_73_sg_state = 5U;
        return false;
    }
    for (uint8_t i = 0U; i < 4U; ++i) {
        if ((first.steps[i] != 0U) && !mc_stepper_is_enabled(static_cast<StepAxis>(i))) {
            mc_dbg_78_sg_refused += 1U;
            mc_dbg_73_sg_state = 5U;
            return false;
        }
    }
    plan_apply(first);
    g_plan           = true;
    g_plan_active    = true;
    g_plan_start_ms  = mc_millis();
    for (uint8_t i = 0U; i < 8U; ++i) { g_hand_hz[i] = 0U; }
    mc_dbg_129_pl_hand_cnt    = 0U;
    mc_dbg_130_pl_hand_hz     = 0U;
    mc_dbg_131_pl_hand_sel_hz = 0U;
    g_running        = true;
    mc_dbg_73_sg_state = 1U;
    if (!mc_steptimer_start(g_cur_hz)) {
        g_running = false;
        g_ramp = false;
        g_multi = false;
        const uint32_t irq = mc_irq_save();
        plan_fold_current();
        plan_end_flags();
        clear_shaper_queue();
        mc_irq_restore(irq);
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 0U;
        mc_dbg_78_sg_refused += 1U;
        return false;
    }
    mc_dbg_132_pl_starts += 1U;
    return true;
}

bool mc_stepgen_plan_active() {
    return g_plan_active;
}

uint32_t mc_stepgen_plan_done() {
    return g_plan_done;
}

uint32_t mc_stepgen_block_total() {
    return g_total_steps;
}

int32_t mc_stepgen_plan_delta(StepAxis axis) {
    const uint8_t i = static_cast<uint8_t>(axis);
    if (i >= 4U) {
        return 0;
    }
    const uint32_t irq = mc_irq_save();
    int32_t d = g_fold[i];
    if (g_cur_open) {
        int32_t e = static_cast<int32_t>(g_mx_emit[i]);
        if (i == 3U && g_la_eligible) {
            e = static_cast<int32_t>(g_la_e_done);
        }
        d += (((g_cur_dirs >> i) & 1U) != 0U) ? e : -e;
    }
    mc_irq_restore(irq);
    return d;
}

int32_t mc_stepgen_plan_take_delta(StepAxis axis) {
    const uint8_t i = static_cast<uint8_t>(axis);
    if ((i >= 4U) || g_running) {
        return 0;
    }
    const uint32_t irq = mc_irq_save();
    const int32_t d = g_fold[i];
    g_fold[i] = 0;
    mc_irq_restore(irq);
    return d;
}

void mc_stepgen_stop() {
    if (g_running || g_is_tail_mode) {
        const uint32_t irq = mc_irq_save();
        mc_steptimer_stop();
        g_running = false;
        g_ramp = false;
        g_multi = false;
        plan_fold_current();
        plan_end_flags();
        clear_shaper_queue();
        mc_irq_restore(irq);
        mc_dbg_95_ac_phase = 0U;
        mc_dbg_73_sg_state = 3U;
    }
}

bool mc_stepgen_set_rate(uint32_t rate_hz) {
    if (!g_running || !mc_steptimer_set_rate(rate_hz)) {
        mc_dbg_78_sg_refused += 1U;
        return false;
    }
    return true;
}

bool mc_stepgen_busy() {
    return g_running || g_is_tail_mode;
}

uint32_t mc_stepgen_remaining() {
    return g_remaining;
}

uint32_t mc_stepgen_endstop_hits() {
    return g_eg_hits;
}

uint8_t mc_stepgen_endstop_last_mask() {
    return g_eg_last;
}

void mc_stepgen_poll() {
    mc_dbg_106_mx_done_x = g_mx_emit[0];
    mc_dbg_107_mx_done_y = g_mx_emit[1];
    mc_dbg_108_mx_done_z = g_mx_emit[2];
    mc_dbg_109_mx_done_e = g_mx_emit[3];
    mc_dbg_110_mx_master = g_mx_master;
    {
        const uint32_t sel = mc_dbg_121_pl_sel;
        mc_dbg_131_pl_hand_sel_hz = (sel < 8U) ? g_hand_hz[sel] : 0U;
    }

    if (mc_is_killed()) {
        return;
    }

    if (mc_dbg_71_sg_stop == 1U) {
        mc_dbg_71_sg_stop = 0U;
        mc_stepgen_stop();
    }

    if (mc_dbg_72_sg_new_rate != 0U) {
        const uint32_t new_rate = mc_dbg_72_sg_new_rate;
        mc_dbg_72_sg_new_rate = 0U;
        mc_stepgen_set_rate(new_rate);
    }

    if (mc_dbg_68_sg_start == 1U) {
        mc_dbg_68_sg_start = 0U;
        if (mc_dbg_56_st_arm != 1U) {
            mc_dbg_78_sg_refused += 1U;
            mc_dbg_73_sg_state = 5U;
        } else if (mc_dbg_57_st_axis > 3U) {
            mc_dbg_78_sg_refused += 1U;
            mc_dbg_73_sg_state = 5U;
        } else {
            const StepAxis axis = static_cast<StepAxis>(mc_dbg_57_st_axis);
            const bool fwd = (mc_dbg_59_st_dir != 0U);
            mc_stepgen_start(axis, fwd, mc_dbg_69_sg_steps, mc_dbg_70_sg_rate_hz);
        }
    }

    mc_dbg_74_sg_remaining = g_remaining;
}

}  // namespace mc
