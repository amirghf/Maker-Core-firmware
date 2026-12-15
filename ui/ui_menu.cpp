//  and and  with andin (step 8.7 - from  and and ‌).
// No ST headers included here. Uses hal, gfx, and encoder only.
#include "ui_menu.h"
#include "ui_colors.h"
#include "ui_icons.h"
#include "ui_touch.h"
#include "../core/gfx.h"
#include "../core/text_format.h"
#include "../core/encoder.h"
#include "../hal/hal_display.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_324_menu_sel_shown   = 0;  // Read-only: Highlighted menu item index (0 to 8)
volatile uint32_t mc_dbg_325_menu_first_shown = 0;  // Read-only: index and    (0 to 4)
volatile uint32_t mc_dbg_326_menu_enter_cnt   = 0;  // Read-only: Count of  and on ‌  BACK
volatile uint32_t mc_dbg_327_menu_enter_idx   = 255; // Read-only: Last enter item index (255 = and failed)
volatile uint32_t mc_dbg_328_menu_force       = 0;  // Write-only: 0 = no effect; 1 = enter menu; 2 = return to HOME screen; 3 to 11 = select 
}

namespace mc {
namespace {

struct MenuItemSpec {
    const char* label;
    uint16_t    accent_color;
};

// ‌neither dark  select‌ (step 8.7)
constexpr uint16_t kSelBg = mc_rgb565(24, 38, 64);

//  9  and with order and index exact (step 8.7:  index 2  HOT BED )
static const MenuItemSpec kMenuItems[9] = {
    { "MOVE",     mc_rgb565(80, 220, 120) },    // 0: move
    { "EXTRUDER", kAccNozzle },                // 1: andin
    { "HOT BED",  kAccBed },                   // 2:   (step 8.7)
    { "SENSORS",  mc_rgb565(170, 120, 255) },  // 3: and
    { "SD CARD",  mc_rgb565(0, 200, 100) },    // 4:  SD
    { "USB OTG",  kYellowBusy },               // 5: USB / arrow USB
    { "DISPLAY",  mc_rgb565(255, 90, 160) },   // 6: settings display (step 8.21)
    { "ABOUT",    kAccFan },                   // 7: inwith and (step 8.18)
    { "BACK",     kLabelGray }                 // 8: from
};

static uint8_t g_menu_sel   = 0U;   // Selected item index (0 to 8)
static uint8_t g_menu_first = 0U;   // First visible row index (0 to 4)
static uint8_t g_menu_step  = 0U;   // step  enter menu (0 to 8, 255 =  )

//    and (row_idx = 0 to 4)
static void draw_menu_row(uint8_t row_idx) {
    const uint8_t item_idx = static_cast<uint8_t>(g_menu_first + row_idx);
    if (item_idx >= 9U) { return; }

    const uint16_t ry = static_cast<uint16_t>(46U + static_cast<uint16_t>(row_idx) * 50U);
    const MenuItemSpec& spec = kMenuItems[item_idx];
    const bool is_sel = (item_idx == g_menu_sel);

    // 1. ‌neither 
    const uint16_t bg = is_sel ? kSelBg : kScreenBg;
    mc_gfx_fill_rect(8U, ry, 448U, 44U, bg);

    // 2. and vertical with 4 pixel side left for  select‌
    if (is_sel) {
        mc_gfx_fill_rect(8U, ry, 4U, 44U, kAccentLine);
    }

    // 3. ‌from area  separator and   from  
    mc_gfx_fill_rect(8U, static_cast<uint16_t>(ry + 44U), 448U, 6U, kScreenBg);
    mc_gfx_hline(14U, static_cast<uint16_t>(ry + 47U), 436U, kDividerGray);

    // 4. and 32 in 32
    const uint16_t icon_color = is_sel ? spec.accent_color : kIconBody;
    mc_icon_menu_item(20U, static_cast<uint16_t>(ry + 6U), item_idx, icon_color, bg);

    // 5.   with scale 2
    const uint16_t text_color = is_sel ? kColorWhite : kLabelGray;
    mc_gfx_text(64U, static_cast<uint16_t>(ry + 15U), spec.label, text_color, bg, 2U);

    // 6. USB / arrow from side  with  2 pixel for  ‌ to  BACK (index 8)
    if (item_idx != 8U) {
        const uint16_t arrow_color = is_sel ? kAccentLine : kDividerGray;
        for (uint16_t i = 0U; i <= 5U; ++i) {
            const uint16_t px = static_cast<uint16_t>(436U + i);
            const uint16_t y_upper = static_cast<uint16_t>(ry + 16U + i);
            const uint16_t y_lower = static_cast<uint16_t>(ry + 28U - i);

            mc_gfx_pixel(px, y_upper, arrow_color);
            mc_gfx_pixel(static_cast<uint16_t>(px + 1U), y_upper, arrow_color);

            mc_gfx_pixel(px, y_lower, arrow_color);
            mc_gfx_pixel(static_cast<uint16_t>(px + 1U), y_lower, arrow_color);
        }
    }
}

//  and and with (3 pixel in x=470)
static void draw_scrollbar() {
    mc_gfx_fill_rect(464U, 46U, 13U, 244U, kScreenBg);  // ‌from and 
    mc_gfx_fill_rect(470U, 46U, 3U, 244U, kBarTrack);

    constexpr uint16_t thumb_h = (244U * 5U) / 9U;  // 135
    const uint16_t thumb_y = static_cast<uint16_t>(46U + (static_cast<uint16_t>(g_menu_first) * (244U - thumb_h)) / 4U);
    mc_gfx_fill_rect(470U, thumb_y, 3U, thumb_h, kAccentLine);
}

//  change select and to‌and window
static void apply_selection_change(uint8_t target_sel) {
    const uint8_t old_sel   = g_menu_sel;
    const uint8_t old_first = g_menu_first;
    g_menu_sel = target_sel;

    // to first new
    if (g_menu_sel < g_menu_first) {
        g_menu_first = g_menu_sel;
    } else if (g_menu_sel > g_menu_first + 4U) {
        g_menu_first = g_menu_sel - 4U;
    }

    mc_dbg_324_menu_sel_shown   = g_menu_sel;
    mc_dbg_325_menu_first_shown = g_menu_first;

    if (g_menu_first == old_first) {
        // change  in  window: from and 2   and new
        const uint8_t old_k = old_sel - old_first;
        const uint8_t new_k = g_menu_sel - g_menu_first;
        draw_menu_row(old_k);
        draw_menu_row(new_k);
    } else {
        // change window: from and  5  and and and
        for (uint8_t k = 0U; k < 5U; ++k) {
            draw_menu_row(k);
        }
        draw_scrollbar();
    }
}

}  // namespace

void mc_ui_menu_open_at(uint8_t item_idx) {
    g_menu_sel = (item_idx < 9U) ? item_idx : 0U;
    g_menu_first = 0U;
    if (g_menu_sel > 4U) {
        g_menu_first = static_cast<uint8_t>(g_menu_sel - 4U);
    }
    g_menu_step = 0U;   // and  entry

    mc_dbg_324_menu_sel_shown   = g_menu_sel;
    mc_dbg_325_menu_first_shown = g_menu_first;

    (void)mc_encoder_take_clicks();
    (void)mc_encoder_take_press();
    mc_ui_touch_reset();
}

void mc_ui_menu_open() {
    mc_ui_menu_open_at(0U);
}

MenuResult mc_ui_menu_poll() {
    (void)mc_dbg_324_menu_sel_shown;
    (void)mc_dbg_325_menu_first_shown;
    (void)mc_dbg_326_menu_enter_cnt;
    (void)mc_dbg_327_menu_enter_idx;

    // 1.  select with with  with mc_dbg_328_menu_force (0 to 11)
    if (mc_dbg_328_menu_force != 0U) {
        const uint32_t force_val = mc_dbg_328_menu_force;
        mc_dbg_328_menu_force = 0U;

        if (force_val == 2U) {
            // return with to HOME screen
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::Back;
        } else if ((force_val >= 3U) && (force_val <= 11U)) {
            // select with  (value - 3)
            const uint8_t target_sel = static_cast<uint8_t>(force_val - 3U);
            if (target_sel != g_menu_sel) {
                apply_selection_change(target_sel);
            }
        }
    }

    // 2.   and‌ enter menu (step‌ 0 to 8)
    if (g_menu_step < 255U) {
        switch (g_menu_step) {
            case 0: // ‌neither 
                mc_display_fill_screen(kScreenBg);
                g_menu_step = 1U;
                return MenuResult::Stay;

            case 1: { // and with + and MENU
                mc_gfx_fill_rect(0U, 0U, 480U, 36U, kTopBarBg);
                mc_gfx_fill_rect(0U, 36U, 480U, 2U, kAccentLine);
                const uint16_t tw = mc_gfx_text_width("MENU", 2U);
                const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
                mc_gfx_text(tx, 10U, "MENU", kColorWhite, kTopBarBg, 2U);
                g_menu_step = 2U;
                return MenuResult::Stay;
            }

            case 2:
            case 3:
            case 4:
            case 5:
            case 6: { //   k (0 to 4)
                const uint8_t k = static_cast<uint8_t>(g_menu_step - 2U);
                draw_menu_row(k);
                g_menu_step++;
                return MenuResult::Stay;
            }

            case 7: // and and
                draw_scrollbar();
                g_menu_step = 8U;
                return MenuResult::Stay;

            case 8: //   and
                g_menu_step = 255U;
                return MenuResult::Stay;

            default:
                g_menu_step = 255U;
                return MenuResult::Stay;
        }
    }

    // 3. filledfrom ‌  andin
    const int32_t clicks = mc_encoder_take_clicks();
    if (clicks != 0) {
        int32_t new_idx = static_cast<int32_t>(g_menu_sel) + clicks;
        while (new_idx < 0) {
            new_idx += 9;
        }
        while (new_idx >= 9) {
            new_idx %= 9;
        }
        const uint8_t target_sel = static_cast<uint8_t>(new_idx);
        if (target_sel != g_menu_sel) {
            apply_selection_change(target_sel);
        }
    }

    // 3.5  (step 8.16): to on  = select and ;  vertical = and 
    bool touch_enter = false;
    {
        const TouchGesture tg = mc_ui_touch_poll();
        const bool in_list = (tg.y >= 46U) && (tg.y < 296U);   // area 5  (  50 pixel from y=46)
        if ((tg.evt == TouchEvt::Tap) && in_list &&
            mc_ui_touch_in_rect(tg.x, tg.y, 8U, 46U, 448U, 250U)) {
            const uint8_t row  = static_cast<uint8_t>((tg.y - 46U) / 50U);
            const uint8_t item = static_cast<uint8_t>(g_menu_first + row);
            if (item < 9U) {
                mc_ui_touch_accept(static_cast<uint32_t>(10U + item));
                if (item != g_menu_sel) {
                    apply_selection_change(item);
                }
                touch_enter = true;
            }
        } else if (((tg.evt == TouchEvt::SwipeUp) || (tg.evt == TouchEvt::SwipeDown)) && in_list) {
            //  to with =  to  ‌and (first = 4);  to  =  to and ‌and (first = 0)
            const uint8_t new_first = (tg.evt == TouchEvt::SwipeUp) ? 4U : 0U;
            if (new_first != g_menu_first) {
                g_menu_first = new_first;
                // select with  window visible 
                if (g_menu_sel < g_menu_first) {
                    g_menu_sel = g_menu_first;
                } else if (g_menu_sel > static_cast<uint8_t>(g_menu_first + 4U)) {
                    g_menu_sel = static_cast<uint8_t>(g_menu_first + 4U);
                }
                mc_dbg_324_menu_sel_shown   = g_menu_sel;
                mc_dbg_325_menu_first_shown = g_menu_first;
                for (uint8_t k = 0U; k < 5U; ++k) {
                    draw_menu_row(k);
                }
                draw_scrollbar();
            }
        }
    }

    // 4. filledfrom button andin ()
    const bool enc_enter = mc_encoder_take_press();
    if (touch_enter || enc_enter) {
        if (g_menu_sel == 8U) { // BACK
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::Back;
        } else if (g_menu_sel == 0U) { // MOVE (step 8.8)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 0U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenMove;
        } else if (g_menu_sel == 1U) { // EXTRUDER (step 8.9)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 1U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenExtruder;
        } else if (g_menu_sel == 2U) { // HOT BED (step 8.10)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 2U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenBed;
        } else if (g_menu_sel == 3U) { // SENSORS (step 8.12)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 3U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenSensors;
        } else if (g_menu_sel == 4U) { // SD CARD (step 8.13)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 4U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenSd;
        } else if (g_menu_sel == 5U) { // USB OTG (step 8.14)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 5U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenOtg;
        } else if (g_menu_sel == 6U) { // DISPLAY (step 8.21)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 6U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenDisplay;
        } else if (g_menu_sel == 7U) { // ABOUT (step 8.18)
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = 7U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::OpenAbout;
        } else {
            mc_dbg_326_menu_enter_cnt = mc_dbg_326_menu_enter_cnt + 1U;
            mc_dbg_327_menu_enter_idx = g_menu_sel;
            //    in step  and ‌and
        }
    }

    return MenuResult::Stay;
}

}  // namespace mc
