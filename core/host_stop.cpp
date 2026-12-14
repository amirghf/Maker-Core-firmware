// Host print stop with STOP (step 13.3). No ST header is included here.
#include "host_stop.h"
#include "host_reply.h"
#include "sd_print.h"
#include "hal_time.h"
#include "../gcode/gcode_dispatch.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_566_host_active      = 0U; // Read-only: 1 = host print active
volatile uint32_t mc_dbg_567_host_latched     = 0U; // Read-only: 1 = stop latch on
volatile uint32_t mc_dbg_568_host_cancel_cnt  = 0U; // Read-only: action:cancel count
volatile uint32_t mc_dbg_569_host_drop_cnt    = 0U; // Read-only: dropped command count
volatile uint32_t mc_dbg_570_host_release_cnt = 0U; // Read-only: latch release count
}

namespace mc {
namespace {
uint32_t g_last_ms      = 0U;
bool     g_has_activity = false;
bool     g_latched      = false;

bool is_blocked(const GcodeCommand& c) {
    if (c.letter == 'G') {
        return (c.number <= 4U) || ((c.number >= 28U) && (c.number <= 30U));
    }
    if (c.letter == 'M') {
        switch (c.number) {
            case 17U: case 104U: case 106U: case 109U: case 140U: case 190U:
            case 303U: case 600U: case 701U: case 702U:
                return true;
            default:
                return false;
        }
    }
    return false;
}
}  // namespace

void mc_host_stop_note_cmd(const GcodeCommand& cmd) {
    const bool move = (cmd.letter == 'G') && ((cmd.number == 0U) || (cmd.number == 1U) || (cmd.number == 28U));
    const bool heat = (cmd.letter == 'M') && ((cmd.number == 109U) || (cmd.number == 190U));
    if (move || heat) {
        g_last_ms      = mc_millis();
        g_has_activity = true;
    }
}

bool mc_host_stop_is_active() {
    if (mc_sdprint_active()) { return false; }
    if (mc_dispatch_active_is_host()) { return true; }
    return g_has_activity &&
           !mc_time_elapsed_ms(g_last_ms, static_cast<uint32_t>(MC_HOST_ACTIVE_WINDOW_S) * 1000U);
}

void mc_host_stop_latch(uint32_t pending_ok) {
    g_latched      = true;
    g_has_activity = false;
    mc_reply_line("//action:cancel");
    mc_dbg_568_host_cancel_cnt = mc_dbg_568_host_cancel_cnt + 1U;
    if (MC_HOST_STOP_SEND_ERROR == 1) {
        mc_reply_line("Error:Printer stopped by user");
    }
    for (uint32_t i = 0U; i < pending_ok; ++i) {
        mc_reply_ok();
    }
}

bool mc_host_stop_filter(const GcodeCommand& cmd) {
    if (!g_latched) { return false; }
    if ((cmd.letter == 'M') && (cmd.number == 110U)) {  // Start new print
        g_latched = false;
        mc_dbg_570_host_release_cnt = mc_dbg_570_host_release_cnt + 1U;
        return false;
    }
    if (is_blocked(cmd)) {
        mc_dbg_569_host_drop_cnt = mc_dbg_569_host_drop_cnt + 1U;
        return true;
    }
    return false;
}

void mc_host_stop_poll() {
    mc_dbg_566_host_active  = mc_host_stop_is_active() ? 1U : 0U;
    mc_dbg_567_host_latched = g_latched ? 1U : 0U;
}
}  // namespace mc
