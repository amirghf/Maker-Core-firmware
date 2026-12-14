#include "gcode_dispatch.h"
#include "../config/mc_config.h"
#include "gcode_handlers.h"
#include "command_queue.h"
#include "log.h"
#include "host_reply.h"
#include "hal_time.h"
#include "sd_print.h"
#include "../core/heat_recover.h"
#include "../core/quick_stop.h"

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_disp_letter     = 0;   // Letter code of last command taken (71 = G, 77 = M, 84 = T)
volatile uint32_t mc_dbg_disp_number     = 0;   // Command number of last command taken
volatile int32_t  mc_dbg_disp_sub        = -1;  // Subcode of last command (or -1)
volatile uint32_t mc_dbg_disp_taken      = 0;   // Total commands taken from queue
volatile uint32_t mc_dbg_disp_done       = 0;   // Commands completed with Done status
volatile uint32_t mc_dbg_disp_unknown    = 0;   // Count of unknown commands (not in table)
volatile uint32_t mc_dbg_disp_errors     = 0;   // Commands returning Error status
volatile uint32_t mc_dbg_disp_busy       = 0;   // 1 = command executing
extern volatile uint32_t mc_dbg_527_sdp_err_cnt; // Count of file commands ending with Error (step 12.3)
}

namespace mc {
namespace {

GcodeCommand       g_cmd;                 // Executing command (approx 236 bytes static)
const GcodeEntry*  g_entry  = nullptr;    // Table entry for executing command
bool               g_active = false;      // Command is executing
bool               g_first  = true;       // First invocation flag for command handler
uint32_t           g_busy_ms = 0;         // Last busy reply timestamp
constexpr uint32_t kBusyIntervalMs = MC_BUSY_REPLY_INTERVAL_MS;   // Busy message interval (from config/mc_config.h)

}  // namespace

bool mc_dispatch_busy() {
    return g_active;
}

bool mc_dispatch_active_is_host() {
    return g_active && (g_cmd.source == 0U);
}

void mc_dispatch_abort() {
    g_active = false;
    g_entry  = nullptr;
    mc_dbg_disp_busy = 0U;
    mc_reply_set_file_mode(false);
}

void mc_dispatch_poll() {
    if (!g_active) {
        if (mc_hrec_hold_queue()) { return; }
        if (!mc_cmdq_pop(g_cmd)) { return; }
        mc_dbg_disp_taken  = mc_dbg_disp_taken + 1U;
        mc_dbg_disp_letter = static_cast<uint32_t>(static_cast<uint8_t>(g_cmd.letter));
        mc_dbg_disp_number = g_cmd.number;
        mc_dbg_disp_sub    = g_cmd.sub;

        g_entry = mc_gcode_find(g_cmd.letter, g_cmd.number, g_cmd.sub);
        if (g_entry == nullptr) {
            mc_dbg_disp_unknown = mc_dbg_disp_unknown + 1U;
            if (g_cmd.letter == 'G') {
                mc_log_value(LogLevel::Warn, "unknown G command", g_cmd.number);
            } else if (g_cmd.letter == 'M') {
                mc_log_value(LogLevel::Warn, "unknown M command", g_cmd.number);
            } else {
                mc_log_value(LogLevel::Warn, "unknown T command", g_cmd.number);
            }
            if (g_cmd.source == 0U) {
                mc_reply_unknown(g_cmd.text);   // Host gets response (echo + ok)
            } else if (g_cmd.source == 1U) {
                mc_sdprint_note_line_done();
            }
            return;
        }
        g_active = true;
        g_first  = true;
        g_busy_ms = mc_millis();
        mc_dbg_disp_busy = 1U;
    }

    mc_reply_set_file_mode(g_cmd.source == 1U);
    const GcodeStatus s = g_entry->handler(g_cmd, g_first);
    mc_reply_set_file_mode(false);

    g_first = false;
    if (s == GcodeStatus::Busy) {
        // Long-running command: report busy every interval (host commands only)
        if (g_cmd.source == 0U && mc_time_elapsed_ms(g_busy_ms, kBusyIntervalMs)) {
            mc_reply_busy();
            g_busy_ms = mc_millis();
        }
        return;
    }

    g_active = false;
    mc_dbg_disp_busy = 0U;
    if (g_cmd.source == 1U) {
        mc_sdprint_note_line_done();
    }
    if (s == GcodeStatus::Error) {
        mc_dbg_disp_errors = mc_dbg_disp_errors + 1U;
        if (g_cmd.source == 1U) {
            mc_dbg_527_sdp_err_cnt = mc_dbg_527_sdp_err_cnt + 1U;
        }
        if (g_cmd.source == 2U) {
            mc_quick_stop();
            mc_reply_line("Error:PRE-PRINT HOMING FAILED");
        }
        mc_log_value(LogLevel::Debug, "gcode command failed", g_cmd.number);
        if (g_cmd.source == 0U) {
            mc_reply_command_failed(g_cmd.letter, g_cmd.number);
        }
    } else if (s == GcodeStatus::DoneReplied) {
        mc_dbg_disp_done = mc_dbg_disp_done + 1U;   // ok sent by handler directly
    } else {
        mc_dbg_disp_done = mc_dbg_disp_done + 1U;
        if (g_cmd.source == 0U) {
            mc_reply_ok();
        }
    }
}

}  // namespace mc
