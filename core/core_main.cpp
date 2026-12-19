// MakerCore core main loop: scheduler and sample test tasks on board.
// No ST headers are included here.
#include "core_main.h"
#include "../hal/hal_board.h"
#include "text_format.h"
#include "scheduler.h"
#include "hal_watchdog.h"
#include "error.h"
#include "log.h"
#include "hal_time.h"
#include "hal_display.h"
#include "gfx.h"
#include "hal_touch.h"
#include "touch.h"
#include "hal_flash.h"
#include "splash.h"
#include "line_reader.h"
#include "gcode_parser.h"
#include "line_check.h"
#include "command_queue.h"
#include "gcode_dispatch.h"
#include "host_reply.h"
#include "adc_sampler.h"
#include "thermistor.h"
#include "output_pwm.h"
#include "heater_ex.h"
#include "heater_bed.h"
#include "temp_limits.h"
#include "temp_protect.h"
#include "temp_report.h"
#include "stepper_out.h"
#include "step_gen.h"
#include "alert.h"
#include "axis_move.h"
#include "motion_queue.h"
#include "planner.h"
#include "motion_modes.h"
#include "extruder.h"
#include "soft_limits.h"
#include "motion_limits.h"
#include "motion_cmd.h"
#include "endstop.h"
#include "endstop_guard.h"
#include "homing.h"
#include "bltouch.h"
#include "probe.h"
#include "filament_sensor.h"
#include "filament_change.h"
#include "filament_load.h"
#include "filament_runout.h"
#include "print_state.h"
#include "sd_print.h"
#include "endstop_print.h"
#include "hal_sd.h"
#include "hal_fs.h"
#include "alert.h"
#include "quick_stop.h"
#include "fw_retract.h"
#include "eeprom_at24.h"
#include "settings_store.h"
#include "settings_boot.h"
#include "encoder.h"
#include "keys.h"
#include "print_ctrl.h"
#include "touch_input.h"
#include "touch_cal_store.h"
#include "disp_settings.h"
#include "host_stop.h"
#include "linear_advance.h"
#include "scurve.h"
#include "zcomp.h"
#include "bed_mesh.h"
#include "input_shaper.h"
#include "kinematics.h"
#include "home_kin.h"
#include "home_virtual.h"
#include "heat_recover.h"
#include "print_prep.h"
#include "noise_sweep.h"
#include "quiet_mode.h"
#include "stepper_idle.h"
#include "../ui/ui_home.h"


// Debug variables; visible in CubeIDE with Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_sched_100ms          = 0;  // Increments every 100 ms
volatile uint32_t mc_dbg_25_sched_1s          = 0;  // Increments every 1 second
volatile uint32_t mc_dbg_26_sched_max_task_us = 0;  // Longest execution time of a single task (microseconds)
volatile uint32_t mc_dbg_184_sched_count       = 0;  // Read-only: Number of registered tasks in scheduler (step 5.11)
volatile uint32_t mc_dbg_kill_request         = 0;  // For testing: writing 1 to this variable executes kill
volatile uint32_t mc_dbg_log_test_request  = 0;  // For testing: writing 1 to this variable logs a few test lines
volatile uint32_t mc_dbg_uptime_s          = 0;  // Seconds since board power-on
volatile uint32_t mc_dbg_heartbeat_count   = 0;  // Number of times 60-second log executed
volatile uint32_t mc_dbg_tft_test_request  = 0;  // For testing: writing 1 to this variable executes display test
volatile uint32_t mc_dbg_tft_step          = 0;  // Current step of display test (0 = idle)
volatile uint32_t mc_dbg_gfx_test_request  = 0;  // For testing: writing 1 to this variable executes graphics test
volatile uint32_t mc_dbg_gfx_fill_ms       = 0;  // Full screen fill time (milliseconds)
volatile uint32_t mc_dbg_gfx_text_ms       = 0;  // Time to draw all text tests (milliseconds)
volatile uint32_t mc_dbg_flash_test_request = 0;  // For testing: writing 1 to this variable executes flash test

volatile uint32_t mc_dbg_flash_test         = 0;  // Test result: 0 = not run, 1 = pass, others = error code
volatile uint32_t mc_dbg_flash_read_ms      = 0;  // Read time for 64 KB (milliseconds)
volatile uint32_t mc_dbg_flash_erase_ms     = 0;  // Erase time for one sector (milliseconds)
volatile uint32_t mc_dbg_flash_write_ms     = 0;  // Write time for 300 bytes (milliseconds)
volatile uint32_t mc_dbg_splash_request     = 0;  // For testing: writing 1 to this variable shows splash screen again
volatile uint32_t mc_dbg_splash_result      = 0;  // Result: 0 = not run, 1 = success, 2 to 5 = error code (details in splash.h)
volatile uint32_t mc_dbg_splash_ms          = 0;  // Total splash screen display time (milliseconds)
volatile uint32_t mc_dbg_gc_result          = 0;  // Parse result: 0 = ok, 1 = empty or comment-only, 2 = bad command word, 3 = bad param, 4 = too many params
volatile uint32_t mc_dbg_gc_letter          = 0;  // Command letter code (71 = G, 77 = M, 84 = T, 0 = none)
volatile uint32_t mc_dbg_gc_number          = 0;  // Command number
volatile int32_t  mc_dbg_gc_sub             = -1; // Subcode (G38.2 -> 2) or -1
volatile uint32_t mc_dbg_gc_params          = 0;  // Parameter count
volatile float    mc_dbg_gc_x               = 0;  // X value (-999 if missing or without number)
volatile float    mc_dbg_gc_y               = 0;  // Y value (same)
volatile float    mc_dbg_gc_z               = 0;  // Z value (same)
volatile float    mc_dbg_gc_e               = 0;  // E value (same)
volatile float    mc_dbg_gc_f               = 0;  // F value (same)
volatile float    mc_dbg_gc_s               = 0;  // S value (same)
volatile uint32_t mc_dbg_cq_pause           = 0;  // For testing: 1 = popping from queue pauses (queue fills up), 0 = normal
volatile uint32_t mc_dbg_cq_full_waits      = 0;  // Number of lines waiting due to full queue (each line counted once)

// Declaration of debug variables defined in gcode/m112.cpp and gcode/m410.cpp (step 10.14)
extern volatile uint32_t mc_dbg_485_estop_cnt;
extern volatile uint32_t mc_dbg_486_qstop_cnt;
extern volatile uint32_t mc_dbg_487_qstop_busy_cnt;

volatile uint32_t mc_dbg_631_cfg_board_id = MC_BOARD_SELECTED;  // Read-only: ID of board selected in config (1 = MW-X1)
}

namespace mc {
namespace {

Scheduler g_main;

void task_100ms() {
    mc_dbg_sched_100ms = mc_dbg_sched_100ms + 1U;
}

void task_1s() {
    mc_dbg_25_sched_1s = mc_dbg_25_sched_1s + 1U;
    mc_dbg_26_sched_max_task_us = g_main.max_task_us();
    mc_dbg_184_sched_count = g_main.count();
    mc_dbg_uptime_s = mc_millis() / 1000U;
    mc_dbg_631_cfg_board_id = MC_BOARD_SELECTED;
}

void task_watchdog_feed() {
    mc_watchdog_feed();
}

void task_kill_test() {
    if (mc_dbg_kill_request != 0U) {
        mc_kill(ErrorCode::Test);
    }
}

void task_log_flush() {
    mc_log_flush();
}

void task_log_test() {
    if (mc_dbg_log_test_request != 0U) {
        mc_dbg_log_test_request = 0U;
        mc_log(LogLevel::Error, "log test error");
        mc_log(LogLevel::Warn, "log test warn");
        mc_log(LogLevel::Info, "log test info");
        mc_log(LogLevel::Debug, "log test debug");
        mc_log_value(LogLevel::Info, "log test value", 12345U);
    }
}

void task_heartbeat() {
    // After Watchdog starts up, if previous reset was by Watchdog, warn only once
    static bool boot_reported = false;
    if ((!boot_reported) && mc_watchdog_active()) {
        boot_reported = true;
        if (mc_watchdog_was_reset()) {
            mc_log(LogLevel::Warn, "last reset was by watchdog");
            mc_alert_raise_id(AlertId::WatchdogReset);
        }
    }

    mc_dbg_heartbeat_count = mc_dbg_heartbeat_count + 1U;
    mc_log_value(LogLevel::Debug, "uptime_s", mc_millis() / 1000U);
    mc_log_value(LogLevel::Debug, "max_task_us", g_main.max_task_us());
}

void task_tft_test() {
    static uint8_t  step    = 0U;   // 0 = idle, 1 to 6 = test steps
    static uint32_t last_ms = 0U;

    if (step == 0U) {
        if (mc_dbg_tft_test_request == 0U) { return; }
        mc_dbg_tft_test_request = 0U;

        const bool ok = mc_display_init();
        if (!ok) {
            mc_log(LogLevel::Error, "display init failed");
            return;
        }
        mc_log(LogLevel::Info, "display init ok");
        mc_display_fill_screen(kColorBlack);   // Black screen first, then turn backlight on
        mc_display_backlight(true);
        last_ms = mc_millis();
        step = 1U;
        mc_dbg_tft_step = step;
        return;
    }

    // Wait at least one second between steps so colors can be seen
    if (!mc_time_elapsed_ms(last_ms, 1000U)) { return; }

    static const uint16_t kColors[5] = { kColorRed, kColorGreen, kColorBlue, kColorWhite, kColorBlack };
    if (step <= 5U) {
        mc_display_fill_screen(kColors[step - 1U]);
    } else {
        // Step 6: Four 60x60 squares in corners on black background
        const uint16_t w = mc_display_width();
        const uint16_t h = mc_display_height();
        mc_display_fill_rect(0U, 0U, 60U, 60U, kColorRed);                                   // Top-left: red
        mc_display_fill_rect(static_cast<uint16_t>(w - 60U), 0U, 60U, 60U, kColorGreen);     // Top-right: green
        mc_display_fill_rect(0U, static_cast<uint16_t>(h - 60U), 60U, 60U, kColorBlue);      // Bottom-left: blue
        mc_display_fill_rect(static_cast<uint16_t>(w - 60U), static_cast<uint16_t>(h - 60U),
                             60U, 60U, kColorWhite);                                         // Bottom-right: white
    }
    last_ms = mc_millis();
    mc_dbg_tft_step = step;
    step = (step >= 6U) ? 0U : static_cast<uint8_t>(step + 1U);
}

void task_gfx_test() {
    if (mc_dbg_gfx_test_request == 0U) { return; }
    mc_dbg_gfx_test_request = 0U;

    if (!mc_display_init()) {
        mc_log(LogLevel::Error, "display init failed");
        return;
    }
    mc_display_fill_screen(kColorBlack);
    mc_display_backlight(true);

    // Full screen fill time
    uint32_t t0 = mc_millis();
    mc_display_fill_screen(kColorBlue);
    mc_dbg_gfx_fill_ms = mc_millis() - t0;
    mc_display_fill_screen(kColorBlack);

    // Screen frame and several shapes
    t0 = mc_millis();
    mc_gfx_rect(0U, 0U, mc_display_width(), mc_display_height(), kColorWhite);
    mc_gfx_rect(4U, 4U, mc_display_width() - 8U, mc_display_height() - 8U, kColorRed);
    mc_gfx_fill_rect(300U, 40U, 60U, 30U, kColorGreen);
    mc_gfx_hline(300U, 80U, 100U, kColorWhite);
    mc_gfx_vline(410U, 40U, 60U, kColorWhite);
    mc_gfx_pixel(420U, 50U, kColorRed);
    mc_gfx_pixel(421U, 50U, kColorGreen);
    mc_gfx_pixel(422U, 50U, kColorBlue);

    // Text in four sizes
    static char title_buf[40];
    uint16_t title_n = 0U;
    title_n = mc_fmt_text(title_buf, static_cast<uint16_t>(sizeof(title_buf)), title_n, "MakerCore | ");
    title_n = mc_fmt_text(title_buf, static_cast<uint16_t>(sizeof(title_buf)), title_n, mc_board_name());
    mc_gfx_text(12U, 12U, title_buf, kColorWhite, kColorBlack, 2U);
    mc_gfx_text(12U, 40U,  "Scale 1: Hello 0123456789", kColorGreen, kColorBlack, 1U);
    mc_gfx_text(12U, 56U,  "Scale 2: Hello 0123", kColorGreen, kColorBlack, 2U);
    mc_gfx_text(12U, 80U,  "Scale 3: Abc 123", kColorBlue, kColorWhite, 3U);
    mc_gfx_text(12U, 112U, "Scale 4: Xyz", kColorRed, kColorBlack, 4U);

    // All ASCII characters in two lines
    mc_gfx_text(12U, 160U,
                " !\"#$%&'()*+,-./0123456789:;<=>?\n"
                "@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_\n"
                "`abcdefghijklmnopqrstuvwxyz{|}~",
                kColorWhite, kColorBlack, 2U);
    mc_dbg_gfx_text_ms = mc_millis() - t0;

    mc_log_value(LogLevel::Info, "gfx fill_ms", mc_dbg_gfx_fill_ms);
    mc_log_value(LogLevel::Info, "gfx text_ms", mc_dbg_gfx_text_ms);
}

}


// Test area: last 4 KB sector of 8 MB flash. No other flash area is written or erased.
constexpr uint32_t kFlashTestAddr = 0x7FF000U;

uint8_t g_flash_buf[4096];

// Flash test. Returns: 1 = pass
// 2 = flash not found, 3 = test sector not empty (nothing written or erased), 4 = erase error,
// 5 = bytes not 0xFF after erase, 6 = write error, 7 = written bytes incorrect,
// 8 = bytes around write range corrupted, 9 = final erase failed or not 0xFF, 10 = read error
uint32_t run_flash_test() {
    if (!mc_flash_init()) { return 2U; }

    // Read speed: 64 KB from flash start (read-only)
    uint32_t t0 = mc_millis();
    for (uint32_t a = 0U; a < 65536U; a += 4096U) {
        if (!mc_flash_read(a, g_flash_buf, 4096U)) { return 10U; }
    }
    mc_dbg_flash_read_ms = mc_millis() - t0;

    // Test sector must be empty, otherwise do nothing
    if (!mc_flash_read(kFlashTestAddr, g_flash_buf, 4096U)) { return 10U; }
    for (uint32_t i = 0U; i < 4096U; ++i) {
        if (g_flash_buf[i] != 0xFFU) { return 3U; }
    }

    // Erase and verify
    t0 = mc_millis();
    if (!mc_flash_erase_sector(kFlashTestAddr)) { return 4U; }
    mc_dbg_flash_erase_ms = mc_millis() - t0;
    if (!mc_flash_read(kFlashTestAddr, g_flash_buf, 4096U)) { return 10U; }
    for (uint32_t i = 0U; i < 4096U; ++i) {
        if (g_flash_buf[i] != 0xFFU) { return 5U; }
    }

    // Write 300 bytes from offset 100 (crosses 256-byte page boundary)
    static uint8_t pattern[300];
    for (uint32_t i = 0U; i < 300U; ++i) {
        pattern[i] = static_cast<uint8_t>(((i * 7U) + 3U) & 0xFFU);
    }
    t0 = mc_millis();
    if (!mc_flash_write(kFlashTestAddr + 100U, pattern, 300U)) { return 6U; }
    mc_dbg_flash_write_ms = mc_millis() - t0;

    if (!mc_flash_read(kFlashTestAddr, g_flash_buf, 4096U)) { return 10U; }
    for (uint32_t i = 0U; i < 4096U; ++i) {
        const bool inside = (i >= 100U) && (i < 400U);
        const uint8_t expected = inside ? pattern[i - 100U] : 0xFFU;
        if (g_flash_buf[i] != expected) { return inside ? 7U : 8U; }
    }

    // Final erase so test sector remains empty
    if (!mc_flash_erase_sector(kFlashTestAddr)) { return 9U; }
    if (!mc_flash_read(kFlashTestAddr, g_flash_buf, 4096U)) { return 10U; }
    for (uint32_t i = 0U; i < 4096U; ++i) {
        if (g_flash_buf[i] != 0xFFU) { return 9U; }
    }
    return 1U;
}

void task_flash_test() {
    if (mc_dbg_flash_test_request == 0U) { return; }
    mc_dbg_flash_test_request = 0U;
    mc_dbg_flash_test = 0U;

    const uint32_t result = run_flash_test();
    mc_dbg_flash_test = result;
    if (result == 1U) {
        mc_log(LogLevel::Info, "flash test pass");
    } else {
        mc_log_value(LogLevel::Error, "flash test failed", result);
    }
}

// Splash screen: once after boot, and whenever mc_dbg_splash_request becomes 1.
void task_splash() {
    static bool boot_done = false;
    if (boot_done && (mc_dbg_splash_request == 0U)) { return; }
    boot_done = true;
    mc_dbg_splash_request = 0U;
    mc_dbg_splash_result = 0U;

    const uint32_t t0 = mc_millis();
    const uint32_t result = mc_splash_show();
    mc_dbg_splash_ms = mc_millis() - t0;
    mc_dbg_splash_result = result;
    mc_ui_notify_splash(result);

    if (result == 1U) {
        mc_log(LogLevel::Info, "splash ok");
    } else {
        mc_log_value(LogLevel::Error, "splash failed", result);
        mc_alert_raise_id(AlertId::SplashFailed, nullptr, result);
    }
}

// Command intake: takes full line, verifies line number and checksum (sends Resend on error),
// parses it, and pushes valid command to queue. If queue is full, line remains in line reader
// (not released) until space opens; line number does not advance in this state.
// This task remains in step 3.5.
void task_cmd_intake() {
    static bool waiting = false;   // This line was already counted due to full queue
    if (!mc_line_ready()) { return; }

    static char cmd_text[kLineMaxChars + 1U];   // Command text after stripping N and *
    const LineCheck chk = mc_line_check(mc_line_text(), cmd_text, sizeof(cmd_text));

    // Step 10.14: Immediate execution path for M112 and M410 before checking full queue
    static GcodeCommand quick_cmd;
    if ((chk == LineCheck::Ok) && (mc_gcode_parse(cmd_text, quick_cmd) == GcodeResult::Ok)) {
        if ((quick_cmd.letter == 'M') && (quick_cmd.number == 112U) && (quick_cmd.sub == -1)) {
            mc_line_release();
            waiting = false;
            if (mc_cmdq_full() || mc_dispatch_busy() || mc_mq_busy()) {
                mc_dbg_487_qstop_busy_cnt = mc_dbg_487_qstop_busy_cnt + 1U;
            }
            mc_dbg_485_estop_cnt = mc_dbg_485_estop_cnt + 1U;
            mc_reply_error("Emergency stop requested (M112)");
            mc_kill(ErrorCode::EmergencyStop);
        }
        if ((quick_cmd.letter == 'M') && (quick_cmd.number == 410U) && (quick_cmd.sub == -1)) {
            mc_line_release();
            waiting = false;
            const bool is_busy = mc_dispatch_busy() || !mc_cmdq_empty() || mc_mq_busy();
            if (is_busy) {
                mc_dbg_487_qstop_busy_cnt = mc_dbg_487_qstop_busy_cnt + 1U;
            }
            mc_dbg_486_qstop_cnt = mc_dbg_486_qstop_cnt + 1U;

            const bool had_active = mc_dispatch_busy();
            const char active_letter = had_active ? static_cast<char>(mc_dbg_disp_letter) : '\0';
            const uint16_t active_num = had_active ? static_cast<uint16_t>(mc_dbg_disp_number) : 0U;

            mc_quick_stop();

            if (had_active) {
                mc_reply_command_failed(active_letter, active_num);
            }
            mc_reply_ok();
            return;
        }
    }

    if (mc_cmdq_full()) {
        if (!waiting) {
            waiting = true;
            mc_dbg_cq_full_waits = mc_dbg_cq_full_waits + 1U;
        }
        return;
    }
    waiting = false;

    mc_log(LogLevel::Debug, mc_line_text());   // Step 3.8: Received line text returned to USB only at Debug level
    mc_line_release();
    if (chk != LineCheck::Ok) {
        mc_line_send_resend(chk);
        return;
    }

    static GcodeCommand cmd;   // static as it is approx 240 bytes
    const GcodeResult r = mc_gcode_parse(cmd_text, cmd);
    mc_dbg_gc_result = static_cast<uint32_t>(r);
    if (r == GcodeResult::Ok) {
        if (mc_host_stop_filter(cmd)) {
            mc_reply_ok();
        } else if ((cmd.letter == 'M') && (cmd.number == 108U) && (cmd.sub == -1) && mc_filchg_waiting_user()) {
            mc_filchg_resume_request(3U);
            mc_reply_ok();
        } else {
            if (!mc_cmdq_push(cmd)) {
                mc_log(LogLevel::Error, "command queue push failed");
                mc_reply_error("Command queue full");
            } else {
                mc_host_stop_note_cmd(cmd);
            }
        }
    } else if (r == GcodeResult::Empty) {
        mc_reply_ok();   // Line was comment-only: host expects ok
    } else {
        mc_log_value(LogLevel::Error, "gcode parse error", static_cast<uint32_t>(r));
        if (r == GcodeResult::BadParam) {
            mc_reply_error("Bad parameter");
        } else if (r == GcodeResult::TooManyParams) {
            mc_reply_error("Too many parameters");
        } else {
            mc_reply_error("Bad command word");
        }
    }
}

}  // namespace mc

extern "C" void mc_core_init_c(void) {
    mc::mc_log(mc::LogLevel::Info, "core ready");
    mc::mc_output_init();   // Step 4.3: Heater and fan PWM (all off)
    mc::mc_stepper_out_init();   // Step 5.1: Stepper outputs (all off)
    mc::mc_stepgen_init();   // Step 5.2
    mc::mc_axis_move_init();   // Step 5.3
    mc::mc_mq_init();   // Step 5.6
    mc::mc_mode_init();   // Step 5.8
    mc::mc_extruder_init();   // Step 5.9
    mc::mc_softlimit_init();   // Step 5.10
    mc::mc_mlim_init();   // Step 5.11
    mc::mc_gmove_init();  // Step 5.11
    mc::mc_kin_init();    // Step 15.1
    mc::mc_hk_init();     // Step 15.7-B-1
    mc::mc_hv_init();     // Step 15.7-B-3
    mc::mc_endstop_init();   // Step 6.1
    mc::mc_eguard_init();   // Step 6.2
    mc::mc_homing_init();   // Step 6.3
    mc::mc_bltouch_init();   // Step 6.5
    mc::mc_filament_init();  // Step 8.16.4: Filament sensor
    mc::mc_filchg_init();    // Step 9.1: Filament change
    mc::mc_fload_init();     // Step 9.2: Filament load and unload
    mc::mc_fw_retract_init(); // Step 15.7: Firmware retract
    mc::mc_hrec_init();      // Step 13.4: Heating error recovery
    mc::mc_filrun_init();    // Step 9.4: Filament runout response
    mc::mc_print_init();     // Step 9.4: Print state
    mc::mc_sdprint_init();   // Step 12.3: Print from SD file
    mc::mc_endstop_print_init(); // Step 10.8: Endstop check during print
    mc::mc_alert_init();     // Step 10.13: System alerts and messages
    mc::mc_probe_init();   // Step 6.6
    mc::mc_eeprom_init();   // Step 7.1
    mc::mc_settings_init();   // Step 7.2
    mc::mc_cfg_boot_init();   // Step 7.4
    mc::mc_encoder_init();   // Step 8.8
    mc::mc_keys_init();      // Step 12.10: Physical START and STOP keys
    mc::g_enc_pressed_at_boot = mc::mc_encoder_is_pressed();   // Step 8.15: Check encoder button pressed at boot
    mc::mc_touchin_init();   // Step 8.15: Touch input service
    mc::mc_tcal_store_init();   // Step 8.15: Touch calibration storage
    mc::mc_dispset_init();   // Step 8.21: Display settings
    mc::mc_quiet_init();     // Step 16.2: Quiet mode
    mc::mc_idle_init();      // Step 16.4: Stepper idle driver cutoff
    mc::mc_noise_init();     // Step 16.1: Noise sweep tool
    mc::mc_sd_hw_init();     // Step 12.1: SD card initialization
    mc::mc_la_init();        // Step 14.1
    mc::mc_scurve_init();    // Step 14.2
    mc::mc_zcomp_init();     // Steps 14.3 and 14.5
    mc::mc_mesh_init();      // Step 14.3
    mc::mc_shaper_init();    // Step 14.4
    mc::mc_ui_init();   // Step 8.2
    mc::g_main.add(mc::task_100ms, 100U);
    mc::g_main.add(mc::task_1s, 1000U);
    mc::g_main.add(mc::task_watchdog_feed, 100U);
    mc::g_main.add(mc::task_kill_test, 100U);
    mc::g_main.add(mc::task_log_flush, 20U);
    mc::g_main.add(mc::task_log_test, 100U);
    mc::g_main.add(mc::task_heartbeat, 60000U);
    mc::g_main.add(mc::task_tft_test, 100U);
    mc::g_main.add(mc::task_gfx_test, 100U);
    mc::g_main.add(mc::mc_touchin_poll, MC_TOUCH_POLL_MS);   // Step 8.15: Touch input
    mc::g_main.add(mc::mc_tcal_store_poll, MC_TOUCH_CAL_STORE_POLL_MS);   // Step 8.15: Touch calibration save
    mc::g_main.add(mc::mc_dispset_poll, MC_DISPSET_POLL_MS);   // Step 8.21: Save display settings
    mc::g_main.add(mc::mc_quiet_poll, MC_QUIET_POLL_MS);       // Step 16.2: Quiet mode EEPROM poll
    mc::g_main.add(mc::mc_idle_poll, MC_IDLE_POLL_MS);         // Step 16.4: Stepper idle monitor poll
    mc::g_main.add(mc::task_flash_test, 100U);
    mc::g_main.add(mc::task_splash, 100U);

    mc::g_main.add(mc::mc_encoder_poll, MC_ENC_POLL_MS);   // Step 8.8: Encoder and buzzer
    mc::g_main.add(mc::mc_keys_poll, MC_KEY_POLL_MS);      // Step 12.10: Physical START and STOP keys
    mc::g_main.add(mc::mc_adc_sampler_poll, mc::kAdcPeriodMs);   // Step 4.1: ADC sampling every 10 ms
    mc::g_main.add(mc::mc_temp_poll, mc::kTempPeriodMs);   // Step 4.2: ADC to temperature conversion every 100 ms
    mc::g_main.add(mc::mc_temp_limits_poll, 100U);   // Step 4.6: Min/max temperature protection
    mc::g_main.add(mc::mc_temp_protect_poll, 100U);   // Step 4.7: Watch heating, thermal runaway, and heater failed
    mc::g_main.add(mc::mc_output_poll, 100U);   // Step 4.3: Update outputs and debug variables
    mc::g_main.add(mc::mc_heater_ex_poll, 100U);   // Step 4.4: Extruder heater PID
    mc::g_main.add(mc::mc_heater_bed_poll, 100U);   // Step 4.5: Bed heater control
    mc::g_main.add(mc::mc_temp_autoreport_poll, 100U);   // Step 4.8: Automatic temperature report (M155)
    mc::g_main.add(mc::mc_stepper_out_poll, 10U);   // Step 5.1: Stepper outputs
    mc::g_main.add(mc::mc_stepgen_poll, 10U);   // Step 5.2: Pulse generation with timer
    mc::g_main.add(mc::mc_axis_move_poll, 10U);   // Step 5.3: Single axis move at constant speed
    mc::g_main.add(mc::mc_noise_poll, 10U);   // Step 16.1: Noise sweep
    mc::g_main.add(mc::mc_mq_poll, 10U);   // Step 5.6: Motion block queue
    mc::g_main.add(mc::mc_plan_poll, 10U);   // Step 5.7: Planner (lookahead and debug variables)
    mc::g_main.add(mc::mc_mode_poll, 100U);   // Step 5.8: Modes and debug variables
    mc::g_main.add(mc::mc_extruder_poll, 100U);   // Step 5.9: Extruder and debug variables
    mc::g_main.add(mc::mc_softlimit_poll, 100U);   // Step 5.10: Soft limits and debug variables
    mc::g_main.add(mc::mc_mlim_poll, 100U);   // Step 5.11
    mc::g_main.add(mc::mc_gmove_poll, 100U);  // Step 5.11
    mc::g_main.add(mc::mc_la_poll, 100U);     // Step 14.1
    mc::g_main.add(mc::mc_scurve_poll, 100U); // Step 14.2
    mc::g_main.add(mc::mc_mesh_poll, 100U);   // Step 14.3
    mc::g_main.add(mc::mc_shaper_poll, 100U); // Step 14.4
    mc::g_main.add(mc::mc_kin_poll, 100U);    // Step 15.1 and 15.2
    mc::g_main.add(mc::mc_hk_poll, 100U);     // Step 15.7-B-1
    mc::g_main.add(mc::mc_hv_poll, 100U);     // Step 15.7-B-3

    mc::g_main.add(mc::mc_endstop_poll, mc::kEndstopPollMs);   // Step 6.1: Read endstops every 1 ms
    mc::g_main.add(mc::mc_eguard_poll, mc::kEguardPollMs);   // Step 6.2: Endstop stop processing
    mc::g_main.add(mc::mc_homing_poll, 100U);   // Step 6.3: Homing debug variables
    mc::g_main.add(mc::mc_bltouch_poll, mc::kBltouchPeriodMs);   // Step 6.5: BLTouch and debug variables
    mc::g_main.add(mc::mc_filament_poll, 10U);   // Step 8.16.4: Filament sensor
    mc::g_main.add(mc::mc_filchg_poll, 100U);   // Step 9.1: Filament change
    mc::g_main.add(mc::mc_fload_poll, 100U);    // Step 9.2: Filament load and unload
    mc::g_main.add(mc::mc_hrec_poll, 50U);      // Step 13.4: Heating error recovery
    mc::g_main.add(mc::mc_filrun_poll, 100U);   // Step 9.4: Filament runout response
    mc::g_main.add(mc::mc_print_poll, 100U);    // Step 9.4: Print state
    mc::g_main.add(mc::mc_sd_hw_poll, MC_SD_POLL_MS); // Step 12.1: SD driver
    mc::g_main.add(mc::mc_fs_poll, 50U);        // Step 12.2: FatFs layer and file system
    mc::g_main.add(mc::mc_sdprint_poll, MC_SDPRINT_POLL_MS); // Step 12.3: Print from SD file
    mc::g_main.add(mc::mc_endstop_print_poll, mc::kEndstopPrintPollMs); // Step 10.8: Endstop check during print
    mc::g_main.add(mc::mc_alert_poll, 100U);    // Step 10.13: Poll alert debug variable
    mc::g_main.add(mc::mc_probe_poll, 100U);   // Step 6.6: G30 and debug variables
    mc::g_main.add(mc::mc_eeprom_poll, mc::kEepromPollMs);   // Step 7.1: EEPROM driver
    mc::g_main.add(mc::mc_settings_poll, mc::kSettingsPollMs);   // Step 7.2: Hardware settings storage
    mc::g_main.add(mc::mc_cfg_boot_poll, mc::kCfgBootPollMs);   // Step 7.4: Automatic settings read at boot
    mc::g_main.add(mc::mc_ui_poll, mc::kUiPollMs);   // Step 8.2: Home screen
    mc::g_main.add(mc::mc_line_poll, 0U);
    mc::g_main.add(mc::task_cmd_intake, 0U);
    mc::g_main.add(mc::mc_dispatch_poll, 0U);
    mc::g_main.add(mc::mc_host_stop_poll, 100U);   // Step 13.3
}

extern "C" void mc_core_loop_c(void) {
    mc::g_main.run();
}
