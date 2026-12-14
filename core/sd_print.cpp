// Implementation of file execution from SD card / file system (steps 12.3, 12.5, 12.6, 12.7).
// No ST or ff.h headers included here.
#include "sd_print.h"
#include "hal_fs.h"
#include "hal_time.h"
#include "command_queue.h"
#include "gcode_parser.h"
#include "gcode_dispatch.h"
#include "motion_queue.h"
#include "planner.h"
#include "log.h"
#include "alert.h"
#include "host_reply.h"
#include "quick_stop.h"
#include "../config/mc_config.h"
#include <stdio.h>

// Debug variables; viewed with Live Expressions in CubeIDE.
extern "C" {
volatile uint32_t mc_dbg_523_sdp_state      = 0U;  // Read-only: 0 Idle, 1 Selected, 2 Printing, 3 Paused, 4 Done, 5 Aborted
volatile uint32_t mc_dbg_524_sdp_pos        = 0U;  // Read-only: Bytes parsed from file so far
volatile uint32_t mc_dbg_525_sdp_size       = 0U;  // Read-only: Selected file size (bytes)
volatile uint32_t mc_dbg_526_sdp_lines      = 0U;  // Read-only: Number of lines queued since print start
volatile uint32_t mc_dbg_527_sdp_err_cnt    = 0U;  // Read-only: Number of file commands completed with Error
volatile uint32_t mc_dbg_528_sdp_skip_cnt   = 0U;  // Read-only: Number of skipped lines
volatile uint32_t mc_dbg_529_sdp_req        = 0U;  // Write-only: 1 = start/resume, 2 = pause, 3 = STOP
volatile uint32_t mc_dbg_530_sdp_pause_cnt  = 0U;  // Read-only: Number of accepted pauses
volatile uint32_t mc_dbg_531_sdp_resume_cnt = 0U;  // Read-only: Number of accepted resumes
volatile uint32_t mc_dbg_532_sdp_stop_cnt   = 0U;  // Read-only: Number of stops via M524 or debug request 3
volatile uint32_t mc_dbg_533_sdp_pct        = 0U;  // Read-only: Progress percentage (0 to 100)
volatile uint32_t mc_dbg_534_sdp_pct_src    = 0U;  // Read-only: 0 = auto, 1 = from M73
volatile uint32_t mc_dbg_535_sdp_elapsed_s  = 0U;  // Read-only: Elapsed print time in seconds
volatile uint32_t mc_dbg_536_sdp_remain_min = 0U;  // Read-only: Remaining time in minutes
volatile uint32_t mc_dbg_537_sdp_lost_cnt   = 0U;  // Read-only: Number of safe stops due to card loss or read error
volatile uint32_t mc_dbg_538_sdp_fake_lost  = 0U;  // Write-only: 1 = simulate card loss
volatile uint32_t mc_dbg_546_sdp_exec_pos   = 0U;  // Read-only: File bytes whose commands have fully executed
volatile uint32_t mc_dbg_547_sdp_inflight   = 0U;  // Read-only: Number of file lines in queue
}

namespace mc {
namespace {

SdPrintState g_state         = SdPrintState::Idle;
FsVolume     g_volume        = FsVolume::Sd;
char         g_filename[96]  = {0};
uint32_t     g_file_size     = 0U;

int32_t      g_m73_percent    = -1;
int32_t      g_m73_remain_min = -1;

uint32_t     g_elapsed_ms    = 0U;
uint32_t     g_last_time_ms  = 0U;

uint16_t     g_m27_interval_s = 0U;
uint32_t     g_m27_last_ms    = 0U;

uint8_t      g_read_buf[128];
uint16_t     g_read_buf_pos   = 0U;
uint16_t     g_read_buf_len   = 0U;

char         g_line_buf[kLineMaxChars + 1U];
uint16_t     g_line_buf_len   = 0U;
bool         g_line_overflow  = false;

GcodeCommand g_pending_cmd;
uint32_t     g_pending_pos    = 0U;
bool         g_has_pending    = false;

constexpr uint16_t kLinePosRingSize = kCmdQueueSize;
struct LinePosRing {
    uint32_t buf[kLinePosRingSize];
    uint8_t head;
    uint8_t tail;
    uint8_t count;

    void clear() {
        head = 0U;
        tail = 0U;
        count = 0U;
    }

    bool push(uint32_t pos) {
        if (count >= kLinePosRingSize) { return false; }
        buf[head] = pos;
        head = static_cast<uint8_t>((head + 1U) % kLinePosRingSize);
        count++;
        return true;
    }

    bool pop(uint32_t& out) {
        if (count == 0U) { return false; }
        out = buf[tail];
        tail = static_cast<uint8_t>((tail + 1U) % kLinePosRingSize);
        count--;
        return true;
    }
};

LinePosRing g_line_pos_ring;
uint32_t    g_exec_pos = 0U;

void sdprint_handle_card_lost(const char* log_msg) {
    mc_dbg_537_sdp_lost_cnt = mc_dbg_537_sdp_lost_cnt + 1U;
    mc_log(LogLevel::Error, log_msg);
    const bool usb = (g_volume == FsVolume::Usb);
    mc_alert_raise(AlertLevel::Error, usb ? "USB DRIVE REMOVED" : "SD CARD REMOVED", "PRINT STOPPED");
    mc_quick_stop();
}

}  // namespace

FsVolume mc_sdprint_volume() {
    return g_volume;
}

void mc_sdprint_note_line_done() {
    uint32_t pos = 0U;
    if (g_line_pos_ring.pop(pos)) {
        g_exec_pos = pos;
    }
    mc_dbg_546_sdp_exec_pos = g_exec_pos;
    mc_dbg_547_sdp_inflight = g_line_pos_ring.count;
}

void mc_sdprint_init() {
    g_state          = SdPrintState::Idle;
    g_volume         = FsVolume::Sd;
    g_filename[0]    = '\0';
    g_file_size      = 0U;
    g_m73_percent    = -1;
    g_m73_remain_min = -1;
    g_elapsed_ms     = 0U;
    g_last_time_ms   = 0U;
    g_m27_interval_s = 0U;
    g_m27_last_ms     = 0U;
    g_read_buf_pos   = 0U;
    g_read_buf_len   = 0U;
    g_line_buf_len   = 0U;
    g_line_overflow  = false;
    g_has_pending    = false;
    g_line_pos_ring.clear();
    g_exec_pos       = 0U;

    mc_dbg_523_sdp_state      = 0U;
    mc_dbg_524_sdp_pos        = 0U;
    mc_dbg_525_sdp_size       = 0U;
    mc_dbg_526_sdp_lines      = 0U;
    mc_dbg_527_sdp_err_cnt    = 0U;
    mc_dbg_528_sdp_skip_cnt   = 0U;
    mc_dbg_529_sdp_req        = 0U;
    mc_dbg_530_sdp_pause_cnt  = 0U;
    mc_dbg_531_sdp_resume_cnt = 0U;
    mc_dbg_532_sdp_stop_cnt   = 0U;
    mc_dbg_533_sdp_pct        = 0U;
    mc_dbg_534_sdp_pct_src    = 0U;
    mc_dbg_535_sdp_elapsed_s  = 0U;
    mc_dbg_536_sdp_remain_min = 0U;
    mc_dbg_537_sdp_lost_cnt   = 0U;
    mc_dbg_538_sdp_fake_lost  = 0U;
    mc_dbg_546_sdp_exec_pos   = 0U;
    mc_dbg_547_sdp_inflight   = 0U;
}

bool mc_sdprint_select(FsVolume v, const char* name) {
    if (mc_sdprint_active()) { return false; }
    if ((name == nullptr) || (name[0] == '\0')) { return false; }

    if (mc_fs_file_is_open()) {
        mc_fs_file_close();
    }

    if (!mc_fs_file_open(v, name)) {
        return false;
    }

    g_volume    = v;
    g_file_size = mc_fs_file_size();

    uint16_t i = 0U;
    while ((name[i] != '\0') && (i < (sizeof(g_filename) - 1U))) {
        g_filename[i] = name[i];
        i++;
    }
    g_filename[i] = '\0';

    g_m73_percent    = -1;
    g_m73_remain_min = -1;
    g_elapsed_ms     = 0U;
    g_read_buf_pos   = 0U;
    g_read_buf_len   = 0U;
    g_line_buf_len   = 0U;
    g_line_overflow  = false;
    g_has_pending    = false;
    g_line_pos_ring.clear();
    g_exec_pos       = 0U;

    mc_dbg_524_sdp_pos        = 0U;
    mc_dbg_525_sdp_size       = g_file_size;
    mc_dbg_526_sdp_lines      = 0U;
    mc_dbg_527_sdp_err_cnt    = 0U;
    mc_dbg_528_sdp_skip_cnt   = 0U;
    mc_dbg_546_sdp_exec_pos   = 0U;
    mc_dbg_547_sdp_inflight   = 0U;

    g_state = SdPrintState::Selected;
    mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
    return true;
}

bool mc_sdprint_start() {
    if (g_state == SdPrintState::Selected) {
        g_elapsed_ms     = 0U;
        g_last_time_ms   = mc_millis();
        g_m73_percent    = -1;
        g_m73_remain_min = -1;
        g_read_buf_pos   = 0U;
        g_read_buf_len   = 0U;
        g_line_buf_len   = 0U;
        g_line_overflow  = false;
        g_has_pending    = false;
        g_line_pos_ring.clear();
        g_exec_pos       = 0U;

        mc_dbg_526_sdp_lines    = 0U;
        mc_dbg_527_sdp_err_cnt  = 0U;
        mc_dbg_528_sdp_skip_cnt = 0U;
        mc_dbg_546_sdp_exec_pos = 0U;
        mc_dbg_547_sdp_inflight = 0U;

        g_state = SdPrintState::Printing;
        mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
        return true;
    } else if (g_state == SdPrintState::Paused) {
        g_last_time_ms = mc_millis();
        mc_dbg_531_sdp_resume_cnt = mc_dbg_531_sdp_resume_cnt + 1U;
        g_state = SdPrintState::Printing;
        mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
        return true;
    }
    return false;
}

bool mc_sdprint_pause() {
    if (g_state == SdPrintState::Printing) {
        mc_dbg_530_sdp_pause_cnt = mc_dbg_530_sdp_pause_cnt + 1U;
        g_state = SdPrintState::Paused;
        mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
        return true;
    }
    return false;
}

bool mc_sdprint_seek(uint32_t pos) {
    if (g_state != SdPrintState::Selected) { return false; }
    if (pos > g_file_size) { return false; }

    if (!mc_fs_file_seek(pos)) { return false; }

    g_read_buf_pos  = 0U;
    g_read_buf_len  = 0U;
    g_line_buf_len  = 0U;
    g_line_overflow = false;
    g_has_pending   = false;
    g_line_pos_ring.clear();
    g_exec_pos      = pos;
    mc_dbg_524_sdp_pos = pos;
    mc_dbg_546_sdp_exec_pos = pos;
    mc_dbg_547_sdp_inflight = 0U;
    return true;
}

void mc_sdprint_abort() {
    g_line_pos_ring.clear();
    g_exec_pos = 0U;
    mc_dbg_546_sdp_exec_pos = 0U;
    mc_dbg_547_sdp_inflight = 0U;

    if ((g_state == SdPrintState::Printing) || (g_state == SdPrintState::Paused)) {
        mc_fs_file_close();
        g_state = SdPrintState::Aborted;
        mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
        mc_log(LogLevel::Info, "SD print stopped");
    } else if (g_state == SdPrintState::Selected) {
        mc_fs_file_close();
        g_state = SdPrintState::Idle;
        mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
    }
}

SdPrintState mc_sdprint_state() {
    return g_state;
}

bool mc_sdprint_active() {
    return (g_state == SdPrintState::Printing) || (g_state == SdPrintState::Paused);
}

uint32_t mc_sdprint_pos() {
    if (g_state == SdPrintState::Done) {
        return g_file_size;
    }
    if (!mc_fs_file_is_open()) { return 0U; }
    const uint32_t fpos = mc_fs_file_pos();
    const uint32_t unconsumed = (g_read_buf_len > g_read_buf_pos) ? (g_read_buf_len - g_read_buf_pos) : 0U;
    const uint32_t pos = (fpos > unconsumed) ? (fpos - unconsumed) : fpos;
    mc_dbg_524_sdp_pos = pos;
    return pos;
}

uint32_t mc_sdprint_size() {
    return g_file_size;
}

const char* mc_sdprint_name() {
    return g_filename;
}

uint8_t mc_sdprint_percent() {
    if (g_m73_percent >= 0) {
        mc_dbg_534_sdp_pct_src = 1U;
        return static_cast<uint8_t>(g_m73_percent);
    }
    mc_dbg_534_sdp_pct_src = 0U;
    if (g_state == SdPrintState::Done) { return 100U; }
    if (g_file_size == 0U) { return 0U; }
    const uint32_t pos = g_exec_pos;
    const uint32_t pct = static_cast<uint32_t>((static_cast<uint64_t>(pos) * 100ULL) / g_file_size);
    return static_cast<uint8_t>((pct > 100U) ? 100U : pct);
}

uint32_t mc_sdprint_elapsed_s() {
    return g_elapsed_ms / 1000U;
}

uint32_t mc_sdprint_remaining_min() {
    if (g_m73_remain_min >= 0) {
        return static_cast<uint32_t>(g_m73_remain_min);
    }
    const uint8_t pct = mc_sdprint_percent();
    if ((pct >= MC_SDPRINT_ETA_MIN_PCT) && (pct < 100U)) {
        const uint32_t elapsed_s = mc_sdprint_elapsed_s();
        const uint32_t remain_s  = (elapsed_s * static_cast<uint32_t>(100U - pct)) / static_cast<uint32_t>(pct);
        return (remain_s + 30U) / 60U;
    }
    return 0U;
}

void mc_sdprint_set_progress(int32_t percent, int32_t remain_min) {
    if (percent >= 0) {
        g_m73_percent = (percent > 100) ? 100 : percent;
    }
    if (remain_min >= 0) {
        g_m73_remain_min = remain_min;
    }
}

void mc_sdprint_set_m27_interval(uint16_t interval_s) {
    g_m27_interval_s = (interval_s > static_cast<uint16_t>(MC_SDPRINT_M27_MAX_S)) ?
                        static_cast<uint16_t>(MC_SDPRINT_M27_MAX_S) : interval_s;
    g_m27_last_ms = mc_millis();
}

void mc_sdprint_poll() {
    (void)mc_dbg_546_sdp_exec_pos;
    (void)mc_dbg_547_sdp_inflight;
    const uint32_t now = mc_millis();

    // 1) Debug requests
    if (mc_dbg_529_sdp_req == 1U) {
        mc_dbg_529_sdp_req = 0U;
        (void)mc_sdprint_start();
    } else if (mc_dbg_529_sdp_req == 2U) {
        mc_dbg_529_sdp_req = 0U;
        (void)mc_sdprint_pause();
    } else if (mc_dbg_529_sdp_req == 3U) {
        mc_dbg_529_sdp_req = 0U;
        mc_dbg_532_sdp_stop_cnt = mc_dbg_532_sdp_stop_cnt + 1U;
        mc_quick_stop();
    } else if (mc_dbg_529_sdp_req != 0U) {
        mc_dbg_529_sdp_req = 0U;
    }

    // 2) Check for card loss (step 12.7)
    if ((g_state == SdPrintState::Printing) || (g_state == SdPrintState::Paused)) {
        const bool fake_lost = (mc_dbg_538_sdp_fake_lost == 1U);
        if (fake_lost) { mc_dbg_538_sdp_fake_lost = 0U; }
        if (fake_lost || !mc_fs_is_mounted(g_volume) || !mc_fs_file_is_open()) {
            sdprint_handle_card_lost("media removed during print");
            return;
        }
    } else if (g_state == SdPrintState::Selected) {
        const bool fake_lost = (mc_dbg_538_sdp_fake_lost == 1U);
        if (fake_lost) { mc_dbg_538_sdp_fake_lost = 0U; }
        if (fake_lost || !mc_fs_is_mounted(g_volume) || !mc_fs_file_is_open()) {
            mc_fs_file_close();
            g_state = SdPrintState::Idle;
            mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
            return;
        }
    } else {
        if (mc_dbg_538_sdp_fake_lost != 0U) {
            mc_dbg_538_sdp_fake_lost = 0U;
        }
    }

    // 3) Timing
    if (g_state == SdPrintState::Printing) {
        if (g_last_time_ms > 0U) {
            g_elapsed_ms += (now - g_last_time_ms);
        }
        g_last_time_ms = now;
    } else {
        g_last_time_ms = now;
    }
    mc_dbg_535_sdp_elapsed_s  = mc_sdprint_elapsed_s();
    mc_dbg_536_sdp_remain_min = mc_sdprint_remaining_min();
    mc_dbg_533_sdp_pct        = mc_sdprint_percent();

    // 4) Auto M27 report
    if ((g_m27_interval_s > 0U) && mc_time_elapsed_ms(g_m27_last_ms, static_cast<uint32_t>(g_m27_interval_s) * 1000U)) {
        g_m27_last_ms = now;
        char msg[80];
        if (mc_sdprint_active()) {
            snprintf(msg, sizeof(msg), "SD printing byte %lu/%lu",
                     static_cast<unsigned long>(mc_sdprint_pos()),
                     static_cast<unsigned long>(mc_sdprint_size()));
        } else {
            snprintf(msg, sizeof(msg), "Not SD printing");
        }
        mc_reply_line(msg);
    }

    // 5) Read and parse file (Printing state only)
    if (g_state != SdPrintState::Printing) {
        return;
    }

    if ((mc_cmdq_count() + MC_SDPRINT_QUEUE_RESERVE) >= mc_cmdq_capacity()) {
        return;
    }

    uint8_t lines_processed = 0U;

    while (lines_processed < 4U) {
        if (g_has_pending) {
            if (mc_cmdq_push(g_pending_cmd)) {
                g_has_pending = false;
                g_line_pos_ring.push(g_pending_pos);
                mc_dbg_547_sdp_inflight = g_line_pos_ring.count;
                mc_dbg_526_sdp_lines = mc_dbg_526_sdp_lines + 1U;
                lines_processed++;
                if ((mc_cmdq_count() + MC_SDPRINT_QUEUE_RESERVE) >= mc_cmdq_capacity()) {
                    break;
                }
                continue;
            } else {
                break;
            }
        }

        if (g_read_buf_pos >= g_read_buf_len) {
            const int32_t br = mc_fs_file_read(g_read_buf, sizeof(g_read_buf));
            if (br < 0) {
                sdprint_handle_card_lost("media read error");
                return;
            }
            if (br == 0) {
                if (g_line_buf_len > 0U) {
                    g_line_buf[g_line_buf_len] = '\0';
                    g_line_buf_len = 0U;
                    if (!g_line_overflow) {
                        static GcodeCommand cmd;
                        GcodeResult r = mc_gcode_parse(g_line_buf, cmd);
                        if (r == GcodeResult::Ok) {
                            cmd.source = 1U;
                            const uint32_t line_end_pos = mc_sdprint_pos();
                            if (mc_cmdq_push(cmd)) {
                                g_line_pos_ring.push(line_end_pos);
                                mc_dbg_547_sdp_inflight = g_line_pos_ring.count;
                                mc_dbg_526_sdp_lines = mc_dbg_526_sdp_lines + 1U;
                            } else {
                                g_pending_cmd = cmd;
                                g_pending_pos = line_end_pos;
                                g_has_pending = true;
                            }
                        } else if (r != GcodeResult::Empty) {
                            mc_dbg_528_sdp_skip_cnt = mc_dbg_528_sdp_skip_cnt + 1U;
                            mc_log(LogLevel::Warn, "SD print line parse error");
                        }
                    } else {
                        g_line_overflow = false;
                        mc_dbg_528_sdp_skip_cnt = mc_dbg_528_sdp_skip_cnt + 1U;
                    }
                    lines_processed++;
                }

                if (!g_has_pending && (g_line_pos_ring.count == 0U) && mc_cmdq_empty() && !mc_dispatch_busy() && !mc_mq_busy()) {
                    mc_fs_file_close();
                    g_state = SdPrintState::Done;
                    g_exec_pos = g_file_size;
                    mc_dbg_546_sdp_exec_pos = g_exec_pos;
                    mc_dbg_523_sdp_state = static_cast<uint32_t>(g_state);
                    mc_dbg_533_sdp_pct   = 100U;
                    mc_reply_line("Done printing file");
                    mc_alert_raise(AlertLevel::Info, g_filename, "PRINT DONE");
                }
                break;
            }
            g_read_buf_pos = 0U;
            g_read_buf_len = static_cast<uint16_t>(br);
        }

        const char c = static_cast<char>(g_read_buf[g_read_buf_pos++]);
        if (c == '\r') {
            continue;
        }

        if (c == '\n') {
            g_line_buf[g_line_buf_len] = '\0';
            const uint16_t line_len = g_line_buf_len;
            g_line_buf_len = 0U;

            if (g_line_overflow) {
                g_line_overflow = false;
                mc_dbg_528_sdp_skip_cnt = mc_dbg_528_sdp_skip_cnt + 1U;
            } else if (line_len > 0U) {
                static GcodeCommand cmd;
                GcodeResult r = mc_gcode_parse(g_line_buf, cmd);
                if (r == GcodeResult::Ok) {
                    cmd.source = 1U;
                    const uint32_t line_end_pos = mc_sdprint_pos();
                    if (mc_cmdq_push(cmd)) {
                        g_line_pos_ring.push(line_end_pos);
                        mc_dbg_547_sdp_inflight = g_line_pos_ring.count;
                        mc_dbg_526_sdp_lines = mc_dbg_526_sdp_lines + 1U;
                    } else {
                        g_pending_cmd = cmd;
                        g_pending_pos = line_end_pos;
                        g_has_pending = true;
                    }
                } else if (r == GcodeResult::Empty) {
                    // Empty line or comment
                } else {
                    mc_dbg_528_sdp_skip_cnt = mc_dbg_528_sdp_skip_cnt + 1U;
                    mc_log(LogLevel::Warn, "SD print line parse error");
                }
            }
            lines_processed++;
            if ((mc_cmdq_count() + MC_SDPRINT_QUEUE_RESERVE) >= mc_cmdq_capacity()) {
                break;
            }
        } else {
            if (!g_line_overflow) {
                if (g_line_buf_len < kLineMaxChars) {
                    g_line_buf[g_line_buf_len++] = c;
                } else {
                    g_line_overflow = true;
                }
            }
        }
    }
}

}  // namespace mc
