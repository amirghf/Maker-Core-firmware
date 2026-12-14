// Recovery and resumption from recoverable heating errors (step 13.4). No ST header is included here.
#include "heat_recover.h"
#include "../config/mc_config.h"
#include "machine_state.h"
#include "../gcode/gcode_dispatch.h"
#include "heater_ex.h"
#include "heater_bed.h"
#include "thermistor.h"
#include "homing.h"
#include "soft_limits.h"
#include "motion_modes.h"
#include "motion_cmd.h"
#include "quick_stop.h"
#include "host_stop.h"
#include "host_reply.h"
#include "temp_wait.h"
#include "pid_autotune.h"
#include "filament_change.h"
#include "filament_load.h"
#include "text_format.h"
#include "hal_time.h"
#include "hal_board.h"
#include "hal_buzzer.h"
#include "log.h"
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_571_hrec_state      = 0U; // Read-only: 0 to 5 according to HrecState
volatile uint32_t mc_dbg_572_hrec_code       = 0U; // Read-only: code of last recoverable error
volatile uint32_t mc_dbg_573_hrec_count      = 0U; // Read-only: continue count
volatile uint32_t mc_dbg_574_hrec_host       = 0U; // Read-only: 1 = host print source
volatile uint32_t mc_dbg_575_hrec_resume_cnt = 0U; // Read-only: completed resume count
volatile uint32_t mc_dbg_576_hrec_req        = 0U; // Read-write: 1 = CONTINUE, 2 = RESET; auto-clears
}

namespace mc {
namespace {

enum class SubMoveRes : uint8_t {
    Busy,
    Done,
    Error
};

HrecState g_state = HrecState::Idle;

int32_t  g_saved_ex_target_x10  = 0;
int32_t  g_saved_bed_target_x10 = 0;
float    g_saved_x              = 0.0f;
float    g_saved_y              = 0.0f;
float    g_saved_z              = 0.0f;
float    g_saved_e              = 0.0f;
float    g_saved_feed           = 1500.0f;
bool     g_saved_rel            = false;
bool     g_saved_e_rel          = false;

bool     g_host_active          = false;
bool     g_parked_z             = false;
bool     g_parked_xy            = false;
bool     g_pos_saved            = false;

uint32_t g_continue_count       = 0U;
uint32_t g_resume_count         = 0U;

uint8_t  g_sub_step             = 0U;
bool     g_sub_first            = true;
GcodeCommand g_sub_cmd          = {};

uint32_t g_last_beep_ms         = 0U;
uint32_t g_busy_ms              = 0U;
uint32_t g_reset_start_ms       = 0U;

bool is_continuable_code(ErrorCode code) {
    return (code == ErrorCode::WatchHeatingEx) ||
           (code == ErrorCode::WatchHeatingBed) ||
           (code == ErrorCode::HeaterFailedEx) ||
           (code == ErrorCode::HeaterFailedBed);
}

SubMoveRes exec_sub_move(const char* gcode_line) {
    if (g_sub_first) {
        if (mc_gcode_parse(gcode_line, g_sub_cmd) != GcodeResult::Ok) {
            return SubMoveRes::Error;
        }
    }
    const GcodeStatus status = mc_gmove_run(g_sub_cmd, g_sub_first);
    g_sub_first = false;

    if (status == GcodeStatus::Error) {
        return SubMoveRes::Error;
    }
    if (status == GcodeStatus::Busy) {
        return SubMoveRes::Busy;
    }
    if (mc_motion_busy()) {
        return SubMoveRes::Busy;
    }

    g_sub_first = true;
    return SubMoveRes::Done;
}

}  // namespace

void mc_hrec_init() {
    g_state = HrecState::Idle;
    g_saved_ex_target_x10  = 0;
    g_saved_bed_target_x10 = 0;
    g_host_active          = false;
    g_parked_z             = false;
    g_parked_xy            = false;
    g_pos_saved            = false;
    g_continue_count       = 0U;
    g_resume_count         = 0U;
    g_sub_step             = 0U;
    g_sub_first            = true;

    mc_dbg_571_hrec_state      = 0U;
    mc_dbg_572_hrec_code       = 0U;
    mc_dbg_573_hrec_count      = 0U;
    mc_dbg_574_hrec_host       = 0U;
    mc_dbg_575_hrec_resume_cnt = 0U;
    mc_dbg_576_hrec_req        = 0U;
}

bool mc_hrec_try(ErrorCode code) {
    if (MC_HEAT_CONTINUE_ENABLE == 0) { return false; }
    if (!is_continuable_code(code)) { return false; }
    if (mc_is_killed()) { return false; }
    if (g_continue_count >= MC_HEAT_CONTINUE_MAX) { return false; }
    if (mc_autotune_active()) { return false; }
    if (mc_heater_ex_test_mode()) { return false; }
    if (mc_filchg_active() || mc_fload_active()) { return false; }

    if (g_state == HrecState::Idle) {
        g_saved_ex_target_x10  = mc_heater_ex_target_x10();
        g_saved_bed_target_x10 = mc_heater_bed_target_x10();
        g_host_active          = mc_host_stop_is_active();
        g_parked_z             = false;
        g_parked_xy            = false;
        g_pos_saved            = false;
        g_sub_step             = 0U;
        g_sub_first            = true;
        g_state                = HrecState::Parking;
    } else if ((g_state == HrecState::Reheat) || (g_state == HrecState::Return)) {
        g_state                = HrecState::WaitUser;
        g_last_beep_ms         = mc_millis();
    }

    (void)mc_heater_ex_set_target_x10(0);
    (void)mc_heater_bed_set_target_x10(0);

    mc_buzzer_play(Sound::Error);

    char line[80];
    uint16_t p = mc_fmt_text(line, sizeof(line), 0U, "echo:Heating error ");
    p = mc_fmt_uint(line, sizeof(line), p, static_cast<uint32_t>(code));
    p = mc_fmt_text(line, sizeof(line), p, " - press CONTINUE or RESET on printer");
    mc_reply_line(line);

    if (g_host_active) {
        mc_reply_line("//action:pause");
    }

    mc_dbg_571_hrec_state = static_cast<uint32_t>(g_state);
    mc_dbg_572_hrec_code  = static_cast<uint32_t>(code);
    mc_dbg_574_hrec_host  = g_host_active ? 1U : 0U;

    return true;
}

void mc_hrec_poll() {
    if (mc_dbg_576_hrec_req != 0U) {
        const uint32_t req = mc_dbg_576_hrec_req;
        mc_dbg_576_hrec_req = 0U;
        if (req == 1U) {
            mc_hrec_continue();
        } else if (req == 2U) {
            mc_hrec_reset_request();
        }
    }

    mc_dbg_571_hrec_state      = static_cast<uint32_t>(g_state);
    mc_dbg_573_hrec_count      = g_continue_count;
    mc_dbg_574_hrec_host       = g_host_active ? 1U : 0U;
    mc_dbg_575_hrec_resume_cnt = g_resume_count;

    if ((g_state != HrecState::Idle) && g_host_active && !mc_dispatch_busy()) {
        if (mc_time_elapsed_ms(g_busy_ms, MC_BUSY_REPLY_INTERVAL_MS)) {
            g_busy_ms = mc_millis();
            mc_reply_busy();
        }
    }

    switch (g_state) {
        case HrecState::Parking: {
            if (mc_motion_busy()) { return; }
            if (mc_dispatch_busy() && !mc_temp_wait_active()) { return; }

            if (mc_temp_wait_active()) {
                mc_temp_wait_abort();
            }

            if (!g_pos_saved) {
                g_saved_x     = mc_position_get(kAxisX);
                g_saved_y     = mc_position_get(kAxisY);
                g_saved_z     = mc_position_get(kAxisZ);
                g_saved_e     = mc_position_get(kAxisE);
                g_saved_feed  = mc_mode_feed_get_mmin();
                g_saved_rel   = mc_mode_relative_get();
                g_saved_e_rel = mc_mode_e_relative_get();

                mc_mode_relative_set(false);
                mc_mode_e_relative_set(false);

                const uint8_t homed = mc_homing_homed_mask();
                g_parked_z  = (homed & 4U) != 0U;
                g_parked_xy = (homed & 3U) == 3U;
                g_pos_saved = true;
            }

            if (g_sub_step == 0U) {
                if (g_parked_z) {
                    float tgt_z = g_saved_z + MC_FILCHG_Z_LIFT_MM;
                    const float max_z = mc_softlimit_max_get(kAxisZ);
                    if (tgt_z > max_z) { tgt_z = max_z; }

                    if (tgt_z > g_saved_z) {
                        char line[64];
                        uint16_t p = mc_fmt_text(line, sizeof(line), 0U, "G1 Z");
                        p = mc_fmt_float(line, sizeof(line), p, tgt_z, 3U);
                        p = mc_fmt_text(line, sizeof(line), p, " F");
                        p = mc_fmt_uint(line, sizeof(line), p, static_cast<uint32_t>(MC_FILCHG_Z_FEED_MM_MIN));

                        const SubMoveRes res = exec_sub_move(line);
                        if (res == SubMoveRes::Error) {
                            mc_log(LogLevel::Warn, "HREC park Z move failed");
                            g_state = HrecState::WaitUser;
                            g_last_beep_ms = mc_millis();
                            return;
                        }
                        if (res == SubMoveRes::Busy) { return; }
                    }
                }
                g_sub_step  = 1U;
                g_sub_first = true;
            }

            if (g_sub_step == 1U) {
                if (g_parked_xy) {
                    float tgt_x = MC_FILCHG_PARK_X_MM;
                    float tgt_y = MC_FILCHG_PARK_Y_MM;

                    const float min_x = mc_softlimit_min_get(kAxisX);
                    const float max_x = mc_softlimit_max_get(kAxisX);
                    const float min_y = mc_softlimit_min_get(kAxisY);
                    const float max_y = mc_softlimit_max_get(kAxisY);

                    if (tgt_x < min_x) { tgt_x = min_x; }
                    if (tgt_x > max_x) { tgt_x = max_x; }
                    if (tgt_y < min_y) { tgt_y = min_y; }
                    if (tgt_y > max_y) { tgt_y = max_y; }

                    char line[64];
                    uint16_t p = mc_fmt_text(line, sizeof(line), 0U, "G1 X");
                    p = mc_fmt_float(line, sizeof(line), p, tgt_x, 3U);
                    p = mc_fmt_text(line, sizeof(line), p, " Y");
                    p = mc_fmt_float(line, sizeof(line), p, tgt_y, 3U);
                    p = mc_fmt_text(line, sizeof(line), p, " F");
                    p = mc_fmt_uint(line, sizeof(line), p, static_cast<uint32_t>(MC_FILCHG_PARK_FEED_MM_MIN));

                    const SubMoveRes res = exec_sub_move(line);
                    if (res == SubMoveRes::Error) {
                        mc_log(LogLevel::Warn, "HREC park XY move failed");
                        g_state = HrecState::WaitUser;
                        g_last_beep_ms = mc_millis();
                        return;
                    }
                    if (res == SubMoveRes::Busy) { return; }
                }
            }

            g_state = HrecState::WaitUser;
            g_last_beep_ms = mc_millis();
            break;
        }

        case HrecState::WaitUser: {
            const uint32_t period = MC_HEAT_CONTINUE_BEEP_PERIOD_S;
            if ((period > 0U) && mc_time_elapsed_ms(g_last_beep_ms, period * 1000U)) {
                g_last_beep_ms = mc_millis();
                mc_buzzer_click(MC_FILCHG_BEEP_MS);
            }
            break;
        }

        case HrecState::Reheat: {
            bool ex_ok = (g_saved_ex_target_x10 <= 0);
            if (!ex_ok) {
                int32_t t = 0;
                if (mc_temp_get_x10(AdcChannel::TempExtruder, &t) &&
                    (t >= (g_saved_ex_target_x10 - (MC_FILCHG_HEAT_BAND_C * 10)))) {
                    ex_ok = true;
                }
            }

            bool bed_ok = (g_saved_bed_target_x10 <= 0);
            if (!bed_ok) {
                int32_t t = 0;
                if (mc_temp_get_x10(AdcChannel::TempBed, &t) &&
                    (t >= (g_saved_bed_target_x10 - (MC_FILCHG_HEAT_BAND_C * 10)))) {
                    bed_ok = true;
                }
            }

            if (ex_ok && bed_ok) {
                g_state = HrecState::Return;
                g_sub_step  = 0U;
                g_sub_first = true;
            }
            break;
        }

        case HrecState::Return: {
            if (g_sub_step == 0U) {
                if (g_parked_xy) {
                    char line[64];
                    uint16_t p = mc_fmt_text(line, sizeof(line), 0U, "G1 X");
                    p = mc_fmt_float(line, sizeof(line), p, g_saved_x, 3U);
                    p = mc_fmt_text(line, sizeof(line), p, " Y");
                    p = mc_fmt_float(line, sizeof(line), p, g_saved_y, 3U);
                    p = mc_fmt_text(line, sizeof(line), p, " F");
                    p = mc_fmt_uint(line, sizeof(line), p, static_cast<uint32_t>(MC_FILCHG_PARK_FEED_MM_MIN));

                    const SubMoveRes res = exec_sub_move(line);
                    if (res == SubMoveRes::Error) {
                        mc_quick_stop();
                        mc_log(LogLevel::Error, "HREC return XY move failed");
                        mc_reply_line("Error:HREC return XY move failed");
                        g_state = HrecState::Idle;
                        return;
                    }
                    if (res == SubMoveRes::Busy) { return; }
                }
                g_sub_step  = 1U;
                g_sub_first = true;
            }

            if (g_sub_step == 1U) {
                if (g_parked_z) {
                    char line[64];
                    uint16_t p = mc_fmt_text(line, sizeof(line), 0U, "G1 Z");
                    p = mc_fmt_float(line, sizeof(line), p, g_saved_z, 3U);
                    p = mc_fmt_text(line, sizeof(line), p, " F");
                    p = mc_fmt_uint(line, sizeof(line), p, static_cast<uint32_t>(MC_FILCHG_Z_FEED_MM_MIN));

                    const SubMoveRes res = exec_sub_move(line);
                    if (res == SubMoveRes::Error) {
                        mc_quick_stop();
                        mc_log(LogLevel::Error, "HREC return Z move failed");
                        mc_reply_line("Error:HREC return Z move failed");
                        g_state = HrecState::Idle;
                        return;
                    }
                    if (res == SubMoveRes::Busy) { return; }
                }
            }

            mc_mode_feed_set(g_saved_feed);
            mc_mode_relative_set(g_saved_rel);
            mc_mode_e_relative_set(g_saved_e_rel);
            mc_position_set(kAxisE, g_saved_e);

            if (g_host_active) {
                mc_reply_line("//action:resume");
            }

            g_resume_count++;
            g_state = HrecState::Idle;
            break;
        }

        case HrecState::Resetting: {
            if (mc_time_elapsed_ms(g_reset_start_ms, MC_HEAT_CONTINUE_RESET_DELAY_MS)) {
                mc_system_reset();
            }
            break;
        }

        case HrecState::Idle:
        default:
            break;
    }
}

void mc_hrec_continue() {
    if (g_state == HrecState::WaitUser) {
        g_continue_count++;
        (void)mc_heater_ex_set_target_x10(g_saved_ex_target_x10);
        (void)mc_heater_bed_set_target_x10(g_saved_bed_target_x10);
        g_state = HrecState::Reheat;
        g_sub_step  = 0U;
        g_sub_first = true;
    }
}

void mc_hrec_reset_request() {
    if ((g_state != HrecState::Idle) && (g_state != HrecState::Resetting)) {
        if (g_host_active) {
            mc_reply_line("//action:cancel");
        }
        mc_quick_stop();
        g_state = HrecState::Resetting;
        g_reset_start_ms = mc_millis();
    }
}

void mc_hrec_abort() {
    g_state = HrecState::Idle;
    g_sub_step  = 0U;
    g_sub_first = true;
    g_pos_saved = false;
}

void mc_hrec_reset_count() {
    g_continue_count = 0U;
}

HrecState mc_hrec_state() {
    return g_state;
}

bool mc_hrec_hold_queue() {
    return g_state != HrecState::Idle;
}

bool mc_hrec_host_waiting() {
    return (g_state != HrecState::Idle) && g_host_active;
}

}  // namespace mc
