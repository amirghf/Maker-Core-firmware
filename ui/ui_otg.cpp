// UI USB OTG screen (step 8.14 & 12.8).
// No ST headers included here. Uses hal, gfx, and encoder only.
#include "ui_otg.h"
#include "ui_fsel.h"
#include "ui_home.h"
#include "ui_colors.h"
#include "ui_touch.h"
#include "../core/gfx.h"
#include "../core/text_format.h"
#include "../core/encoder.h"
#include "../hal/hal_display.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_354_otg_sel_shown = 2;   // Read-only: Focused item index (0 to 2)
volatile uint32_t mc_dbg_355_otg_enter_cnt = 0;   // Read-only: Count of  on item  BACK
volatile uint32_t mc_dbg_356_otg_enter_idx = 255; // Read-only: Last enter item index (255 = and failed)
volatile uint32_t mc_dbg_357_otg_force     = 0;   // Write-only: 0 = no effect; 1 = from  screen; 2 = return to menu; 3 to 5 = andand on item (value - 3)
volatile uint32_t mc_dbg_358_otg_fake      = 0;   // Write-only:    screen USB OTG (Bit 7 = activation)
}

namespace mc {
namespace {

constexpr uint16_t kSelBg    = mc_rgb565(24, 38, 64);
constexpr uint16_t kAccMedia = kYellowBusy; // USB OTG accent color in menu

static uint8_t g_otg_sel        = 2U; // Initial focus on BACK (index 2)
static uint8_t g_otg_step       = 0U; // Entry render step (0 to 5, 255 = normal operation)
static uint8_t g_otg_live_cycle = 0U; // Live update cycle (0 to 1)
static uint8_t g_cached_status_code = 255U;

// 0 = not present, 1 = ready, 2 = error, 3 = busy
static uint8_t read_otg_fake_status_code() {
    const uint32_t fake = mc_dbg_358_otg_fake;
    const bool present = (fake & 0x01U) != 0U;
    const bool error   = (fake & 0x02U) != 0U;
    const bool busy    = (fake & 0x04U) != 0U;

    if (!present) { return 0U; }
    if (error)   { return 2U; }
    if (busy)    { return 3U; }
    return 1U;
}

static void draw_fake_status_card() {
    constexpr uint16_t bx = 8U;
    constexpr uint16_t by = 46U;
    constexpr uint16_t bw = 464U;
    constexpr uint16_t bh = 56U;

    mc_gfx_fill_rect(bx, by, bw, bh, kCardBg);
    mc_gfx_rect(bx, by, bw, bh, kCardBorder);

    mc_gfx_fill_rect(bx, by, 4U, bh, kAccMedia);
    mc_gfx_text(22U, 54U, "CAPACITY", kLabelGray, kCardBg, 1U);

    const uint8_t st_code = read_otg_fake_status_code();
    const bool present = ((mc_dbg_358_otg_fake & 0x01U) != 0U);

    const char* cap_str = present ? "14.9 GB" : "---";
    mc_gfx_fill_rect(22U, 70U, 150U, 16U, kCardBg);
    mc_gfx_text(22U, 70U, cap_str, kColorWhite, kCardBg, 2U);

    const char* badge_text = "NO DRIVE";
    uint16_t badge_bg = kCardBg;
    uint16_t badge_fg = kLabelGray;

    if (st_code == 1U) {
        badge_text = "READY";
        badge_bg   = kColorGreen;
        badge_fg   = kScreenBg;
    } else if (st_code == 2U) {
        badge_text = "ERROR";
        badge_bg   = kColorRed;
        badge_fg   = kColorWhite;
    } else if (st_code == 3U) {
        badge_text = "BUSY";
        badge_bg   = kYellowBusy;
        badge_fg   = kScreenBg;
    }

    constexpr uint16_t badge_x = 352U;
    constexpr uint16_t badge_y = 61U;
    constexpr uint16_t badge_w = 112U;
    constexpr uint16_t badge_h = 26U;

    mc_gfx_fill_rect(badge_x, badge_y, badge_w, badge_h, badge_bg);
    const uint16_t tw = mc_gfx_text_width(badge_text, 2U);
    const uint16_t tx = static_cast<uint16_t>(badge_x + (badge_w - tw) / 2U);
    mc_gfx_text(tx, 66U, badge_text, badge_fg, badge_bg, 2U);

    g_cached_status_code = st_code;
}

static void draw_fake_file_list_area() {
    static const uint16_t kRowY[4] = { 112U, 146U, 180U, 214U };
    static const char* kSampleFiles[4] = {
        "BENCHY.GCO",
        "CALIBRATION.GCO",
        "BRACKET_V2.GCO",
        "TEST_CUBE.GCO"
    };

    const uint8_t st_code = read_otg_fake_status_code();

    for (uint8_t r = 0U; r < 4U; ++r) {
        const uint16_t ry = kRowY[r];
        mc_gfx_fill_rect(8U, ry, 380U, 32U, kCardBg);
        mc_gfx_rect(8U, ry, 380U, 32U, kCardBorder);

        if (st_code == 0U) {
            if (r == 0U) {
                mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), "INSERT USB DRIVE", kLabelGray, kCardBg, 2U);
            }
        } else if (st_code == 2U) {
            if (r == 0U) {
                mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), "READ ERROR", kColorRed, kCardBg, 2U);
            }
        } else {
            mc_gfx_text(22U, static_cast<uint16_t>(ry + 8U), kSampleFiles[r], kColorWhite, kCardBg, 2U);
        }
    }

    mc_gfx_fill_rect(20U, 270U, 200U, 16U, kScreenBg);
    mc_gfx_text(20U, 270U, "FILES", kLabelGray, kScreenBg, 2U);

    if (st_code == 1U) {
        mc_gfx_text(92U, 270U, "4", kColorWhite, kScreenBg, 2U);
    } else {
        mc_gfx_text(92U, 270U, "---", kLabelGray, kScreenBg, 2U);
    }
}

static void draw_fake_otg_item(uint8_t item_idx) {
    if (item_idx >= 3U) { return; }
    const bool focused = (item_idx == g_otg_sel);

    if (item_idx == 0U) { // UP
        constexpr uint16_t bx = 396U;
        constexpr uint16_t by = 112U;
        constexpr uint16_t bw = 76U;
        constexpr uint16_t bh = 66U;

        const uint16_t bg_col     = focused ? kSelBg : kCardBg;
        const uint16_t border_col = focused ? kAccentLine : kCardBorder;
        const uint16_t tri_col    = focused ? kColorWhite : kLabelGray;

        mc_gfx_fill_rect(bx, by, bw, bh, bg_col);
        mc_gfx_rect(bx, by, bw, bh, border_col);

        constexpr uint16_t cx = 434U;
        constexpr uint16_t y_top = 140U;
        for (uint16_t i = 0U; i <= 9U; ++i) {
            const uint16_t hx = static_cast<uint16_t>(cx - i);
            const uint16_t hy = static_cast<uint16_t>(y_top + i);
            const uint16_t hw = static_cast<uint16_t>(2U * i + 1U);
            mc_gfx_hline(hx, hy, hw, tri_col);
        }
    } else if (item_idx == 1U) { // DOWN button
        constexpr uint16_t bx = 396U;
        constexpr uint16_t by = 180U;
        constexpr uint16_t bw = 76U;
        constexpr uint16_t bh = 66U;

        const uint16_t bg_col     = focused ? kSelBg : kCardBg;
        const uint16_t border_col = focused ? kAccentLine : kCardBorder;
        const uint16_t tri_col    = focused ? kColorWhite : kLabelGray;

        mc_gfx_fill_rect(bx, by, bw, bh, bg_col);
        mc_gfx_rect(bx, by, bw, bh, border_col);

        constexpr uint16_t cx = 434U;
        constexpr uint16_t y_top = 208U;
        for (uint16_t i = 0U; i <= 9U; ++i) {
            const uint16_t width_idx = static_cast<uint16_t>(9U - i);
            const uint16_t hx = static_cast<uint16_t>(cx - width_idx);
            const uint16_t hy = static_cast<uint16_t>(y_top + i);
            const uint16_t hw = static_cast<uint16_t>(2U * width_idx + 1U);
            mc_gfx_hline(hx, hy, hw, tri_col);
        }
    } else if (item_idx == 2U) { // button from
        constexpr uint16_t bx = 324U;
        constexpr uint16_t by = 258U;
        constexpr uint16_t bw = 148U;
        constexpr uint16_t bh = 44U;

        const uint16_t bg_col     = focused ? kSelBg : kCardBg;
        const uint16_t fg_col     = focused ? kColorWhite : kLabelGray;
        const uint16_t border_col = focused ? kAccentLine : kCardBorder;

        mc_gfx_fill_rect(bx, by, bw, bh, bg_col);
        mc_gfx_rect(bx, by, bw, bh, border_col);

        const uint16_t tw = mc_gfx_text_width("BACK", 2U);
        const uint16_t tx = static_cast<uint16_t>(bx + (bw - tw) / 2U);
        const uint16_t ty = static_cast<uint16_t>(by + (bh - 16U) / 2U);
        mc_gfx_text(tx, ty, "BACK", fg_col, bg_col, 2U);
    }
}

static void apply_fake_otg_selection(uint8_t target_sel) {
    if (target_sel >= 3U) { return; }
    const uint8_t old_sel = g_otg_sel;
    g_otg_sel = target_sel;
    mc_dbg_354_otg_sel_shown = g_otg_sel;

    if (old_sel != g_otg_sel) {
        draw_fake_otg_item(old_sel);
        draw_fake_otg_item(g_otg_sel);
    }
}

}  // namespace

void mc_ui_otg_open() {
    mc_dbg_354_otg_sel_shown = 2U;
    mc_dbg_355_otg_enter_cnt = 0U;
    mc_dbg_356_otg_enter_idx = 255U;
    mc_dbg_357_otg_force     = 0U;

    if ((mc_dbg_358_otg_fake & 0x80U) != 0U) {
        g_otg_sel            = 2U;
        g_otg_step           = 0U;
        g_otg_live_cycle     = 0U;
        g_cached_status_code = 255U;
        (void)mc_encoder_take_clicks();
        (void)mc_encoder_take_press();
        mc_ui_touch_reset();
    } else {
        mc_ui_fsel_open(FsVolume::Usb, "USB OTG", kAccMedia);
    }
}

OtgResult mc_ui_otg_poll() {
    if ((mc_dbg_358_otg_fake & 0x80U) == 0U) {
        const FselResult res = mc_ui_fsel_poll();
        mc_dbg_354_otg_sel_shown = mc_dbg_540_fsel_cursor;
        if (res == FselResult::Back) { return OtgResult::Back; }
        if (res == FselResult::Picked) { return OtgResult::Picked; }
        return OtgResult::Stay;
    }

    //  fake
    if (mc_dbg_357_otg_force != 0U) {
        const uint32_t force_val = mc_dbg_357_otg_force;
        mc_dbg_357_otg_force = 0U;

        if (force_val == 2U) {
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return OtgResult::Back;
        } else if ((force_val >= 3U) && (force_val <= 5U)) {
            const uint8_t target_sel = static_cast<uint8_t>(force_val - 3U);
            if (target_sel != g_otg_sel) {
                apply_fake_otg_selection(target_sel);
            }
        }
    }

    if (g_otg_step < 255U) {
        switch (g_otg_step) {
            case 0:
                mc_display_fill_screen(kScreenBg);
                g_otg_step = 1U;
                return OtgResult::Stay;

            case 1: {
                mc_gfx_fill_rect(0U, 0U, 480U, 36U, kTopBarBg);
                mc_gfx_fill_rect(0U, 36U, 480U, 2U, kAccentLine);
                const uint16_t tw = mc_gfx_text_width("USB OTG", 2U);
                const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
                mc_gfx_text(tx, 10U, "USB OTG", kColorWhite, kTopBarBg, 2U);
                g_otg_step = 2U;
                return OtgResult::Stay;
            }

            case 2:
                draw_fake_status_card();
                g_otg_step = 3U;
                return OtgResult::Stay;

            case 3:
                draw_fake_file_list_area();
                g_otg_step = 4U;
                return OtgResult::Stay;

            case 4:
                draw_fake_otg_item(0U);
                draw_fake_otg_item(1U);
                g_otg_step = 5U;
                return OtgResult::Stay;

            case 5:
                draw_fake_otg_item(2U);
                g_otg_step = 255U;
                return OtgResult::Stay;

            default:
                g_otg_step = 255U;
                return OtgResult::Stay;
        }
    }

    // 
    {
        const TouchGesture tg = mc_ui_touch_poll();
        if ((tg.evt == TouchEvt::Tap) && mc_ui_touch_in_rect(tg.x, tg.y, 324U, 258U, 148U, 44U)) {
            mc_ui_touch_accept(20U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return OtgResult::Back;
        }
    }

    int32_t clicks = mc_encoder_take_clicks(); // step 15.7
#if (MC_UI_OTG_ENC_REVERSE != 0)
    clicks = -clicks;
#endif
    if (clicks != 0) {
        int32_t new_idx = static_cast<int32_t>(g_otg_sel) + clicks;
        while (new_idx < 0) { new_idx += 3; }
        while (new_idx >= 3) { new_idx %= 3; }
        const uint8_t target_sel = static_cast<uint8_t>(new_idx);
        if (target_sel != g_otg_sel) {
            apply_fake_otg_selection(target_sel);
        }
    }

    if (mc_encoder_take_press()) {
        if (g_otg_sel == 2U) {
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return OtgResult::Back;
        } else {
            mc_dbg_355_otg_enter_cnt = mc_dbg_355_otg_enter_cnt + 1U;
            mc_dbg_356_otg_enter_idx = g_otg_sel;
        }
    }

    const uint8_t cycle = g_otg_live_cycle;
    g_otg_live_cycle = static_cast<uint8_t>((g_otg_live_cycle + 1U) % 2U);

    if (cycle == 0U) {
        const uint8_t st_code = read_otg_fake_status_code();
        if (st_code != g_cached_status_code) {
            draw_fake_status_card();
            draw_fake_file_list_area();
        }
    }

    return OtgResult::Stay;
}

}  // namespace mc
