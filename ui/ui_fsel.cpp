// UI file selection screen (step 12.8 & 15.7).
// No ST headers included here.
#include "ui_fsel.h"
#include "ui_colors.h"
#include "ui_touch.h"
#include "../core/gfx.h"
#include "../core/text_format.h"
#include "../core/encoder.h"
#include "../core/sd_print.h"
#include "../hal/hal_display.h"
#include "../hal/hal_buzzer.h"
#include "../hal/hal_time.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_539_fsel_total    = 0U; // Read-only: Count of G-code files
volatile uint32_t mc_dbg_540_fsel_cursor   = 255U; // Read-only: index file highlighted; 255 = BACK
volatile uint32_t mc_dbg_541_fsel_pick_cnt = 0U; // Read-only: Count of successful selections
volatile uint32_t mc_dbg_542_fsel_pick_res = 0U; // Read-only: result select
volatile uint32_t mc_dbg_543_fsel_vol      = 0U; // Read-only: volume: 0 none, 1 SD, 2 USB
volatile uint32_t mc_dbg_663_fsel_enc_rev  = 0U; // Read-only: 1 = encoder click direction is inverted on file list page, 0 = normal (step 15.7)
}

namespace mc {
namespace {

constexpr uint16_t kSelBg = mc_rgb565(24, 38, 64);
static const uint16_t kRowY[4] = { 112U, 146U, 180U, 214U };

static FsVolume    g_fsel_vol          = FsVolume::Sd;
static const char* g_fsel_title        = "SD CARD";
static uint16_t    g_fsel_accent_color = kColorGreen;
static bool        g_fsel_enc_reverse  = false; // step 15.7

static uint32_t g_fsel_total_files = 0U;
static uint32_t g_fsel_cursor      = 255U; // 255 = BACK
static uint32_t g_fsel_win_start   = 0U;
static uint8_t  g_fsel_step        = 0U;
static uint8_t  g_fsel_status_key  = 0xFF; // step 12.8

// Static cache for 4 visible rows (step 15.7-الف-۱-ب)
struct FselRowCache {
    char     name[MC_FSEL_NAME_MAX];
    bool     valid;
};

static FselRowCache g_fsel_row_cache[4];
static uint32_t     g_fsel_cache_win_start = 0xFFFFFFFFU;
static uint32_t     g_fsel_last_enc_ms     = 0U;
static uint32_t     g_fsel_last_rescan_ms  = 0U;

static bool     g_msg_shown        = false;
static char     g_msg_text[24]     = {0};
static uint32_t g_msg_start_ms     = 0U;

static bool char_to_upper(char c, char& u) {
    if ((c >= 'a') && (c <= 'z')) {
        u = static_cast<char>(c - 'a' + 'A');
        return true;
    }
    u = c;
    return true;
}

static bool ext_match(const char* ext, const char* target) {
    uint16_t i = 0U;
    while ((ext[i] != '\0') && (target[i] != '\0')) {
        char u1 = '\0', u2 = '\0';
        (void)char_to_upper(ext[i], u1);
        (void)char_to_upper(target[i], u2);
        if (u1 != u2) { return false; }
        i++;
    }
    return (ext[i] == '\0') && (target[i] == '\0');
}

static bool is_valid_gcode_ext(const char* filename) {
    if (filename == nullptr) { return false; }
    int32_t dot_idx = -1;
    int32_t len = 0;
    while (filename[len] != '\0') {
        if (filename[len] == '.') {
            dot_idx = len;
        }
        len++;
    }
    if ((dot_idx <= 0) || (dot_idx >= (len - 1))) {
        return false;
    }
    const char* ext = &filename[dot_idx + 1];
    return ext_match(ext, MC_FSEL_EXT_1) ||
           ext_match(ext, MC_FSEL_EXT_2) ||
           ext_match(ext, MC_FSEL_EXT_3);
}

static uint32_t fsel_scan_and_count() {
    if (!mc_fs_is_mounted(g_fsel_vol)) {
        return 0U;
    }
    if (!mc_fs_dir_open(g_fsel_vol)) {
        return 0U;
    }

    char name[MC_FSEL_NAME_MAX + 16U];
    uint32_t size = 0U;
    bool is_dir = false;
    uint32_t count = 0U;
    uint32_t scanned = 0U;

    while (mc_fs_dir_next(name, sizeof(name), &size, &is_dir) && (scanned < MC_FSEL_MAX_SCAN)) {
        scanned++;
        if (is_dir) { continue; }
        uint16_t nlen = 0U;
        while (name[nlen] != '\0') { nlen++; }
        if (nlen >= MC_FSEL_NAME_MAX) { continue; }
        if (is_valid_gcode_ext(name)) {
            count++;
        }
    }
    mc_fs_dir_close();
    return count;
}

static uint8_t fsel_status_key() {
    uint8_t key = 0U;
    if (mc_fs_is_mounted(g_fsel_vol))    { key |= 1U; }
    if (mc_fs_media_present(g_fsel_vol)) { key |= 2U; }
    if (mc_fs_mount_failed(g_fsel_vol))  { key |= 4U; }
    if (mc_sdprint_active())            { key |= 8U; }
    return key;
}

// Fills the 4-row static cache for the current g_fsel_win_start (step 15.7-الف-۱-ب)
static void fsel_load_window_cache() {
    for (uint8_t r = 0U; r < 4U; ++r) {
        g_fsel_row_cache[r].name[0] = '\0';
        g_fsel_row_cache[r].valid   = false;
    }
    g_fsel_cache_win_start = g_fsel_win_start;

    if ((g_fsel_total_files == 0U) || !mc_fs_is_mounted(g_fsel_vol)) {
        return;
    }
    if (!mc_fs_dir_open(g_fsel_vol)) {
        return;
    }

    char name[MC_FSEL_NAME_MAX + 16U];
    uint32_t size = 0U;
    bool is_dir = false;
    uint32_t matching_idx = 0U;
    uint8_t rows_cached = 0U;
    uint32_t scanned = 0U;

    while (mc_fs_dir_next(name, sizeof(name), &size, &is_dir) && (scanned < MC_FSEL_MAX_SCAN)) {
        scanned++;
        if (is_dir) { continue; }
        uint16_t nlen = 0U;
        while (name[nlen] != '\0') { nlen++; }
        if (nlen >= MC_FSEL_NAME_MAX) { continue; }

        if (is_valid_gcode_ext(name)) {
            if (matching_idx >= g_fsel_win_start && (rows_cached < 4U)) {
                uint16_t i = 0U;
                while ((name[i] != '\0') && (i < (MC_FSEL_NAME_MAX - 1U))) {
                    g_fsel_row_cache[rows_cached].name[i] = name[i];
                    i++;
                }
                g_fsel_row_cache[rows_cached].name[i] = '\0';
                g_fsel_row_cache[rows_cached].valid = true;
                rows_cached++;
            }
            matching_idx++;
        }
    }
    mc_fs_dir_close();
}

static bool fsel_read_name_at(uint32_t target_idx, char* out_name, uint16_t cap) {
    if ((out_name == nullptr) || (cap == 0U)) {
        return false;
    }
    // Check if target_idx is inside current cached window
    if (g_fsel_cache_win_start == g_fsel_win_start && target_idx >= g_fsel_win_start) {
        const uint32_t offset = target_idx - g_fsel_win_start;
        if (offset < 4U && g_fsel_row_cache[offset].valid) {
            uint16_t i = 0U;
            const char* fname = g_fsel_row_cache[offset].name;
            while ((fname[i] != '\0') && (i < (cap - 1U))) {
                out_name[i] = fname[i];
                i++;
            }
            out_name[i] = '\0';
            return true;
        }
    }

    if (!mc_fs_is_mounted(g_fsel_vol) || !mc_fs_dir_open(g_fsel_vol)) {
        return false;
    }

    char name[MC_FSEL_NAME_MAX + 16U];
    uint32_t size = 0U;
    bool is_dir = false;
    uint32_t count = 0U;
    uint32_t scanned = 0U;
    bool found = false;

    while (mc_fs_dir_next(name, sizeof(name), &size, &is_dir) && (scanned < MC_FSEL_MAX_SCAN)) {
        scanned++;
        if (is_dir) { continue; }
        uint16_t nlen = 0U;
        while (name[nlen] != '\0') { nlen++; }
        if (nlen >= MC_FSEL_NAME_MAX) { continue; }

        if (is_valid_gcode_ext(name)) {
            if (count == target_idx) {
                uint16_t i = 0U;
                while ((name[i] != '\0') && (i < (cap - 1U))) {
                    out_name[i] = name[i];
                    i++;
                }
                out_name[i] = '\0';
                found = true;
                break;
            }
            count++;
        }
    }
    mc_fs_dir_close();
    return found;
}

static void fsel_show_msg(const char* msg) {
    g_msg_shown = true;
    uint16_t i = 0U;
    while ((msg[i] != '\0') && (i < (sizeof(g_msg_text) - 1U))) {
        g_msg_text[i] = msg[i];
        i++;
    }
    g_msg_text[i] = '\0';
    g_msg_start_ms = mc_millis();

    mc_gfx_fill_rect(0U, 0U, 480U, 36U, kTopBarBg);
    mc_gfx_fill_rect(0U, 36U, 480U, 2U, kAccentLine);
    const uint16_t tw = mc_gfx_text_width(g_msg_text, 2U);
    const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
    mc_gfx_text(tx, 10U, g_msg_text, kColorRed, kTopBarBg, 2U);
}

static void fsel_poll_msg() {
    if (!g_msg_shown) { return; }
    if (mc_time_elapsed_ms(g_msg_start_ms, MC_UI_HOME_MSG_MS)) {
        g_msg_shown = false;
        mc_gfx_fill_rect(0U, 0U, 480U, 36U, kTopBarBg);
        mc_gfx_fill_rect(0U, 36U, 480U, 2U, kAccentLine);
        const uint16_t tw = mc_gfx_text_width(g_fsel_title, 2U);
        const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
        mc_gfx_text(tx, 10U, g_fsel_title, kColorWhite, kTopBarBg, 2U);
    }
}

static void draw_status_card() {
    constexpr uint16_t bx = 8U;
    constexpr uint16_t by = 46U;
    constexpr uint16_t bw = 464U;
    constexpr uint16_t bh = 56U;

    mc_gfx_fill_rect(bx, by, bw, bh, kCardBg);
    mc_gfx_rect(bx, by, bw, bh, kCardBorder);

    mc_gfx_fill_rect(bx, by, 4U, bh, g_fsel_accent_color);
    mc_gfx_text(22U, 54U, "FREE", kLabelGray, kCardBg, 1U);

    const bool mounted = mc_fs_is_mounted(g_fsel_vol);
    char cap_str[20];
    if (!mounted) {
        mc_fmt_text(cap_str, sizeof(cap_str), 0U, "---");
    } else {
        const uint32_t free_mb = mc_fs_free_mb(g_fsel_vol);
        if (free_mb < 1024U) {
            uint16_t p = mc_fmt_uint(cap_str, sizeof(cap_str), 0U, free_mb);
            (void)mc_fmt_text(cap_str, sizeof(cap_str), p, " MB");
        } else {
            const float gb = static_cast<float>(free_mb) / 1024.0f;
            uint16_t p = mc_fmt_float(cap_str, sizeof(cap_str), 0U, gb, 1U);
            (void)mc_fmt_text(cap_str, sizeof(cap_str), p, " GB");
        }
    }

    mc_gfx_fill_rect(22U, 70U, 150U, 16U, kCardBg);
    mc_gfx_text(22U, 70U, cap_str, kColorWhite, kCardBg, 2U);

    const char* badge_text = (g_fsel_vol == FsVolume::Sd) ? "NO CARD" : "NO DRIVE";
    uint16_t badge_bg = kCardBg;
    uint16_t badge_fg = kLabelGray;

    if (mc_sdprint_active() && mounted) {
        badge_text = "BUSY";
        badge_bg   = kYellowBusy;
        badge_fg   = kScreenBg;
    } else if (mounted) {
        badge_text = "READY";
        badge_bg   = kColorGreen;
        badge_fg   = kScreenBg;
    } else if (mc_fs_mount_failed(g_fsel_vol)) {
        badge_text = "ERROR";
        badge_bg   = kColorRed;
        badge_fg   = kColorWhite;
    } else if (!mc_fs_media_present(g_fsel_vol)) {
        badge_text = (g_fsel_vol == FsVolume::Sd) ? "NO CARD" : "NO DRIVE";
        badge_bg   = kCardBg;
        badge_fg   = kLabelGray;
    }

    constexpr uint16_t badge_x = 352U;
    constexpr uint16_t badge_y = 61U;
    constexpr uint16_t badge_w = 112U;
    constexpr uint16_t badge_h = 26U;

    mc_gfx_fill_rect(badge_x, badge_y, badge_w, badge_h, badge_bg);
    const uint16_t tw = mc_gfx_text_width(badge_text, 2U);
    const uint16_t tx = static_cast<uint16_t>(badge_x + (badge_w - tw) / 2U);
    mc_gfx_text(tx, 66U, badge_text, badge_fg, badge_bg, 2U);
}

// Redraws a single row from static cache (step 15.7-الف-۱-ب)
static void draw_file_row(uint8_t row_idx) {
    if (row_idx >= 4U) { return; }
    const uint16_t ry = kRowY[row_idx];
    const bool media_ok = mc_fs_media_present(g_fsel_vol);
    const bool mount_err = mc_fs_mount_failed(g_fsel_vol);

    if (g_fsel_total_files == 0U) {
        mc_gfx_fill_rect(8U, ry, 380U, 32U, kCardBg);
        mc_gfx_rect(8U, ry, 380U, 32U, kCardBorder);
        if (row_idx == 0U) {
            if (!media_ok) {
                const char* msg = (g_fsel_vol == FsVolume::Sd) ? "INSERT SD CARD" : "INSERT USB DRIVE";
                mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), msg, kLabelGray, kCardBg, 2U);
            } else if (mount_err) {
                mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), "READ ERROR", kColorRed, kCardBg, 2U);
            } else {
                mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), "NO FILES", kLabelGray, kCardBg, 2U);
            }
        }
    } else {
        const uint32_t file_idx = g_fsel_win_start + row_idx;
        const bool valid_file = (file_idx < g_fsel_total_files) && g_fsel_row_cache[row_idx].valid;

        if (!valid_file) {
            mc_gfx_fill_rect(8U, ry, 380U, 32U, kCardBg);
            mc_gfx_rect(8U, ry, 380U, 32U, kCardBorder);
        } else {
            const bool focused = (g_fsel_cursor == file_idx);
            const uint16_t bg_col = focused ? kSelBg : kCardBg;
            const uint16_t border_col = focused ? kAccentLine : kCardBorder;

            mc_gfx_fill_rect(8U, ry, 380U, 32U, bg_col);
            mc_gfx_rect(8U, ry, 380U, 32U, kCardBorder);
            if (focused) {
                mc_gfx_rect(8U, ry, 380U, 32U, border_col);
                mc_gfx_rect(9U, static_cast<uint16_t>(ry + 1U), 378U, 30U, border_col);
            }

            char disp_name[32];
            uint16_t i = 0U;
            const char* fname = g_fsel_row_cache[row_idx].name;
            while ((fname[i] != '\0') && (i < 31U)) {
                disp_name[i] = fname[i];
                i++;
            }
            disp_name[i] = '\0';
            mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), disp_name, kColorWhite, bg_col, 2U);
        }
    }
}

static void draw_file_list_area() {
    if (g_fsel_cache_win_start != g_fsel_win_start) {
        fsel_load_window_cache();
    }
    for (uint8_t r = 0U; r < 4U; ++r) {
        draw_file_row(r);
    }

    mc_gfx_fill_rect(20U, 270U, 200U, 16U, kScreenBg);
    mc_gfx_text(20U, 270U, "FILES", kLabelGray, kScreenBg, 2U);

    if (mc_fs_is_mounted(g_fsel_vol)) {
        char cnt_str[12];
        mc_fmt_uint(cnt_str, sizeof(cnt_str), 0U, g_fsel_total_files);
        mc_gfx_text(92U, 270U, cnt_str, kColorWhite, kScreenBg, 2U);
    } else {
        mc_gfx_text(92U, 270U, "---", kLabelGray, kScreenBg, 2U);
    }
}

static void draw_back_button(bool focused) {
    constexpr uint16_t bx = 324U;
    constexpr uint16_t by = 258U;
    constexpr uint16_t bw = 148U;
    constexpr uint16_t bh = 44U;

    const uint16_t bg_col     = focused ? kSelBg : kCardBg;
    const uint16_t fg_col     = focused ? kColorWhite : kLabelGray;
    const uint16_t border_col = focused ? kAccentLine : kCardBorder;

    mc_gfx_fill_rect(bx, by, bw, bh, bg_col);
    mc_gfx_rect(bx, by, bw, bh, border_col);
    if (focused) {
        mc_gfx_rect(static_cast<uint16_t>(bx + 1U), static_cast<uint16_t>(by + 1U),
                    static_cast<uint16_t>(bw - 2U), static_cast<uint16_t>(bh - 2U), border_col);
    }

    const uint16_t tw = mc_gfx_text_width("BACK", 2U);
    const uint16_t tx = static_cast<uint16_t>(bx + (bw - tw) / 2U);
    const uint16_t ty = static_cast<uint16_t>(by + (bh - 16U) / 2U);
    mc_gfx_text(tx, ty, "BACK", fg_col, bg_col, 2U);
}

static void draw_fsel_buttons() {
    // UP button (0)
    {
        constexpr uint16_t bx = 396U;
        constexpr uint16_t by = 112U;
        constexpr uint16_t bw = 76U;
        constexpr uint16_t bh = 66U;

        mc_gfx_fill_rect(bx, by, bw, bh, kCardBg);
        mc_gfx_rect(bx, by, bw, bh, kCardBorder);

        constexpr uint16_t cx = 434U;
        constexpr uint16_t y_top = 140U;
        for (uint16_t i = 0U; i <= 9U; ++i) {
            const uint16_t hx = static_cast<uint16_t>(cx - i);
            const uint16_t hy = static_cast<uint16_t>(y_top + i);
            const uint16_t hw = static_cast<uint16_t>(2U * i + 1U);
            mc_gfx_hline(hx, hy, hw, kLabelGray);
        }
    }

    // DOWN button (1)
    {
        constexpr uint16_t bx = 396U;
        constexpr uint16_t by = 180U;
        constexpr uint16_t bw = 76U;
        constexpr uint16_t bh = 66U;

        mc_gfx_fill_rect(bx, by, bw, bh, kCardBg);
        mc_gfx_rect(bx, by, bw, bh, kCardBorder);

        constexpr uint16_t cx = 434U;
        constexpr uint16_t y_top = 208U;
        for (uint16_t i = 0U; i <= 9U; ++i) {
            const uint16_t width_idx = static_cast<uint16_t>(9U - i);
            const uint16_t hx = static_cast<uint16_t>(cx - width_idx);
            const uint16_t hy = static_cast<uint16_t>(y_top + i);
            const uint16_t hw = static_cast<uint16_t>(2U * width_idx + 1U);
            mc_gfx_hline(hx, hy, hw, kLabelGray);
        }
    }

    // BACK button (2)
    draw_back_button(g_fsel_cursor == 255U);
}

static void update_cursor_window() {
    if (g_fsel_total_files == 0U) {
        g_fsel_cursor = 255U;
        g_fsel_win_start = 0U;
    } else {
        if (g_fsel_cursor != 255U) {
            if (g_fsel_cursor >= g_fsel_total_files) {
                g_fsel_cursor = g_fsel_total_files - 1U;
            }
            if (g_fsel_cursor < g_fsel_win_start) {
                g_fsel_win_start = g_fsel_cursor;
            } else if (g_fsel_cursor >= (g_fsel_win_start + 4U)) {
                g_fsel_win_start = g_fsel_cursor - 3U;
            }
        }
    }
    mc_dbg_540_fsel_cursor = g_fsel_cursor;
}

static FselResult trigger_file_pick(uint32_t file_idx) {
    if (mc_sdprint_active()) {
        mc_buzzer_click(MC_UI_REFUSE_BEEP_MS);
        fsel_show_msg("PRINT ACTIVE");
        mc_dbg_542_fsel_pick_res = 4U;
        return FselResult::Stay;
    }
    if (!mc_fs_is_mounted(g_fsel_vol)) {
        mc_dbg_542_fsel_pick_res = 3U;
        return FselResult::Stay;
    }

    char name[MC_FSEL_NAME_MAX];
    if (!fsel_read_name_at(file_idx, name, sizeof(name))) {
        mc_buzzer_click(MC_UI_REFUSE_BEEP_MS);
        fsel_show_msg("OPEN FAILED");
        mc_dbg_542_fsel_pick_res = 2U;
        return FselResult::Stay;
    }

    if (mc_sdprint_select(g_fsel_vol, name)) {
        mc_dbg_542_fsel_pick_res = 1U;
        mc_dbg_541_fsel_pick_cnt = mc_dbg_541_fsel_pick_cnt + 1U;
        mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
        return FselResult::Picked;
    } else {
        mc_buzzer_click(MC_UI_REFUSE_BEEP_MS);
        fsel_show_msg("OPEN FAILED");
        mc_dbg_542_fsel_pick_res = 2U;
        return FselResult::Stay;
    }
}

}  // namespace

void mc_ui_fsel_open(FsVolume v, const char* title, uint16_t accent_color) {
    g_fsel_vol          = v;
    g_fsel_title        = title;
    g_fsel_accent_color = accent_color;
    g_fsel_enc_reverse  = (v == FsVolume::Usb) ? (MC_UI_OTG_ENC_REVERSE != 0) : (MC_UI_SD_ENC_REVERSE != 0); // step 15.7
    mc_dbg_663_fsel_enc_rev = g_fsel_enc_reverse ? 1U : 0U; // step 15.7

    g_fsel_total_files  = fsel_scan_and_count();
    g_fsel_status_key   = fsel_status_key();
    g_fsel_cursor       = 255U; // BACK
    g_fsel_win_start    = 0U;
    g_fsel_step         = 0U;
    g_msg_shown         = false;
    g_fsel_last_enc_ms  = mc_millis();
    g_fsel_last_rescan_ms = mc_millis();

    fsel_load_window_cache(); // Initial cache load

    mc_dbg_539_fsel_total    = g_fsel_total_files;
    mc_dbg_540_fsel_cursor   = 255U;
    mc_dbg_542_fsel_pick_res = 0U;
    mc_dbg_543_fsel_vol      = (v == FsVolume::Sd) ? 1U : 2U;

    (void)mc_encoder_take_clicks();
    (void)mc_encoder_take_press();
    mc_ui_touch_reset();
}

FselResult mc_ui_fsel_poll() {
    fsel_poll_msg();
    mc_dbg_663_fsel_enc_rev = g_fsel_enc_reverse ? 1U : 0U; // step 15.7

    if (g_fsel_step < 255U) {
        switch (g_fsel_step) {
            case 0:
                mc_display_fill_screen(kScreenBg);
                g_fsel_step = 1U;
                return FselResult::Stay;

            case 1: {
                mc_gfx_fill_rect(0U, 0U, 480U, 36U, kTopBarBg);
                mc_gfx_fill_rect(0U, 36U, 480U, 2U, kAccentLine);
                const uint16_t tw = mc_gfx_text_width(g_fsel_title, 2U);
                const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
                mc_gfx_text(tx, 10U, g_fsel_title, kColorWhite, kTopBarBg, 2U);
                g_fsel_step = 2U;
                return FselResult::Stay;
            }

            case 2:
                draw_status_card();
                g_fsel_step = 3U;
                return FselResult::Stay;

            case 3:
                draw_file_list_area();
                g_fsel_step = 4U;
                return FselResult::Stay;

            case 4:
                draw_fsel_buttons();
                g_fsel_step = 255U;
                return FselResult::Stay;

            default:
                g_fsel_step = 255U;
                return FselResult::Stay;
        }
    }

    // Touch input processing
    {
        const TouchGesture tg = mc_ui_touch_poll();
        if (tg.evt == TouchEvt::Tap) {
            // BACK Button
            if (mc_ui_touch_in_rect(tg.x, tg.y, 324U, 258U, 148U, 44U)) {
                mc_ui_touch_accept(20U);
                (void)mc_encoder_take_clicks();
                (void)mc_encoder_take_press();
                return FselResult::Back;
            }
            // UP Button
            if (mc_ui_touch_in_rect(tg.x, tg.y, 396U, 112U, 76U, 66U)) {
                mc_ui_touch_accept(20U);
                if (g_fsel_win_start >= 4U) {
                    g_fsel_win_start -= 4U;
                } else {
                    g_fsel_win_start = 0U;
                }
                fsel_load_window_cache();
                draw_file_list_area();
            }
            // DOWN Button
            if (mc_ui_touch_in_rect(tg.x, tg.y, 396U, 180U, 76U, 66U)) {
                mc_ui_touch_accept(20U);
                if ((g_fsel_win_start + 4U) < g_fsel_total_files) {
                    g_fsel_win_start += 4U;
                }
                fsel_load_window_cache();
                draw_file_list_area();
            }
            // File rows (0 to 3)
            for (uint8_t r = 0U; r < 4U; ++r) {
                if (mc_ui_touch_in_rect(tg.x, tg.y, 8U, kRowY[r], 380U, 32U)) {
                    mc_ui_touch_accept(20U);
                    const uint32_t picked_idx = g_fsel_win_start + r;
                    if (picked_idx < g_fsel_total_files) {
                        const uint32_t old_cursor = g_fsel_cursor;
                        g_fsel_cursor = picked_idx;
                        update_cursor_window();
                        if (old_cursor < g_fsel_total_files && old_cursor >= g_fsel_win_start && old_cursor < (g_fsel_win_start + 4U)) {
                            draw_file_row(static_cast<uint8_t>(old_cursor - g_fsel_win_start));
                        }
                        draw_file_row(r);
                        if (old_cursor == 255U) {
                            draw_back_button(false);
                        }
                        return trigger_file_pick(picked_idx);
                    }
                }
            }
        }
    }

    // Encoder navigation processing (step 15.7-الف-۱-ب)
    int32_t clicks = mc_encoder_take_clicks();
    if (g_fsel_enc_reverse) {
        clicks = -clicks;
    }
    if (clicks != 0) {
        const uint32_t now_ms = mc_millis();
        g_fsel_last_enc_ms = now_ms;

        const uint32_t old_cursor    = g_fsel_cursor;
        const uint32_t old_win_start = g_fsel_win_start;

        if (g_fsel_total_files == 0U) {
            g_fsel_cursor = 255U;
        } else {
            const uint32_t max_pos = g_fsel_total_files; // 255 mapped to max_pos
            uint32_t cur_pos = (g_fsel_cursor == 255U) ? max_pos : g_fsel_cursor;

            if (clicks > 0) {
                for (int32_t c = 0; c < clicks; ++c) {
                    cur_pos = (cur_pos + 1U) % (max_pos + 1U);
                }
            } else {
                for (int32_t c = 0; c < (-clicks); ++c) {
                    cur_pos = (cur_pos == 0U) ? max_pos : (cur_pos - 1U);
                }
            }

            g_fsel_cursor = (cur_pos == max_pos) ? 255U : cur_pos;
            update_cursor_window();
        }

        // Fast redraw logic
        if (g_fsel_win_start != old_win_start) {
            fsel_load_window_cache();
            draw_file_list_area();
            if ((old_cursor == 255U) || (g_fsel_cursor == 255U)) {
                draw_back_button(g_fsel_cursor == 255U);
            }
        } else if (g_fsel_cursor != old_cursor) {
            if (old_cursor < g_fsel_total_files && old_cursor >= g_fsel_win_start && old_cursor < (g_fsel_win_start + 4U)) {
                draw_file_row(static_cast<uint8_t>(old_cursor - g_fsel_win_start));
            }
            if (g_fsel_cursor < g_fsel_total_files && g_fsel_cursor >= g_fsel_win_start && g_fsel_cursor < (g_fsel_win_start + 4U)) {
                draw_file_row(static_cast<uint8_t>(g_fsel_cursor - g_fsel_win_start));
            }
            if ((old_cursor == 255U) || (g_fsel_cursor == 255U)) {
                draw_back_button(g_fsel_cursor == 255U);
            }
        }
    }

    if (mc_encoder_take_press()) {
        if (g_fsel_cursor == 255U) {
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return FselResult::Back;
        } else if (g_fsel_cursor < g_fsel_total_files) {
            return trigger_file_pick(g_fsel_cursor);
        }
    }

    // Periodic status and directory rescan (step 15.7-الف-۱-ب)
    const uint32_t now_ms = mc_millis();
    if (mc_time_elapsed_ms(g_fsel_last_rescan_ms, MC_FSEL_RESCAN_MS)) {
        // Postpone rescan if encoder active in last 300 ms
        if ((now_ms - g_fsel_last_enc_ms) >= 300U) {
            g_fsel_last_rescan_ms = now_ms;
            const uint32_t new_total = fsel_scan_and_count();
            const uint8_t  new_key   = fsel_status_key();
            if ((new_total != g_fsel_total_files) || (new_key != g_fsel_status_key)) {
                g_fsel_total_files    = new_total;
                mc_dbg_539_fsel_total = new_total;
                g_fsel_status_key     = new_key;
                update_cursor_window();
                fsel_load_window_cache();
                draw_status_card();
                draw_file_list_area();
            }
        }
    }

    return FselResult::Stay;
}

}  // namespace mc
