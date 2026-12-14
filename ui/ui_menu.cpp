// لیست منو و پیمایش با انکودر (step 8.7 - بfromطراحی ظاهر و اسکرول یک‌جا).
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
volatile uint32_t mc_dbg_324_menu_sel_shown   = 0;  // خواندنی: اندیس آیتم هایلایت‌شده منو (0 to 8)
volatile uint32_t mc_dbg_325_menu_first_shown = 0;  // خواندنی: اندیس اولین ردیف قابل مشاهده (0 to 4)
volatile uint32_t mc_dbg_326_menu_enter_cnt   = 0;  // خواندنی: تعداد اینترهای منو on آیتم‌های غیر BACK
volatile uint32_t mc_dbg_327_menu_enter_idx   = 255; // خواندنی: اندیس آیتم آخرین اینتر (255 = هنوز نشده)
volatile uint32_t mc_dbg_328_menu_force       = 0;  // نوشتنی: 0 = بی‌اثر; 1 = ورود به منو; 2 = برگشت به صفحه اصلی; 3 to 11 = انتخاب آیتم
}

namespace mc {
namespace {

struct MenuItemSpec {
    const char* label;
    uint16_t    accent_color;
};

// پس‌زمینه تیره ردیف انتخاب‌شده (step 8.7)
constexpr uint16_t kSelBg = mc_rgb565(24, 38, 64);

// لیست 9 آیتم منو با ترتیب و اندیس دقیق (step 8.7: آیتم اندیس 2 برابر HOT BED است)
static const MenuItemSpec kMenuItems[9] = {
    { "MOVE",     mc_rgb565(80, 220, 120) },    // 0: حرکت
    { "EXTRUDER", kAccNozzle },                // 1: اکسترودر
    { "HOT BED",  kAccBed },                   // 2: بستر داغ (step 8.7)
    { "SENSORS",  mc_rgb565(170, 120, 255) },  // 3: سنسورها
    { "SD CARD",  mc_rgb565(0, 200, 100) },    // 4: کارت SD
    { "USB OTG",  kYellowBusy },               // 5: فلش USB
    { "DISPLAY",  mc_rgb565(255, 90, 160) },   // 6: تنظیمات نمایشگر (step 8.21)
    { "ABOUT",    kAccFan },                   // 7: درباره منو (step 8.18)
    { "BACK",     kLabelGray }                 // 8: بfromگشت
};

static uint8_t g_menu_sel   = 0U;   // اندیس آیتم انتخاب‌شده (0 to 8)
static uint8_t g_menu_first = 0U;   // اندیس اولین ردیف دیده‌شده (0 to 4)
static uint8_t g_menu_step  = 0U;   // گام نقاشی ورود به منو (0 to 8, 255 = کار عادی)

// رسم یک ردیف منو (row_idx = 0 to 4)
static void draw_menu_row(uint8_t row_idx) {
    const uint8_t item_idx = static_cast<uint8_t>(g_menu_first + row_idx);
    if (item_idx >= 9U) { return; }

    const uint16_t ry = static_cast<uint16_t>(46U + static_cast<uint16_t>(row_idx) * 50U);
    const MenuItemSpec& spec = kMenuItems[item_idx];
    const bool is_sel = (item_idx == g_menu_sel);

    // 1. پس‌زمینه ردیف
    const uint16_t bg = is_sel ? kSelBg : kScreenBg;
    mc_gfx_fill_rect(8U, ry, 448U, 44U, bg);

    // 2. نوار عمودی باریک 4 پیکسلی سمت چپ برای ردیف انتخاب‌شده
    if (is_sel) {
        mc_gfx_fill_rect(8U, ry, 4U, 44U, kAccentLine);
    }

    // 3. پاک‌سfromی ناحیه خط جداکننده و رسم خط نfromک زیر ردیف
    mc_gfx_fill_rect(8U, static_cast<uint16_t>(ry + 44U), 448U, 6U, kScreenBg);
    mc_gfx_hline(14U, static_cast<uint16_t>(ry + 47U), 436U, kDividerGray);

    // 4. آیکون 32 در 32
    const uint16_t icon_color = is_sel ? spec.accent_color : kIconBody;
    mc_icon_menu_item(20U, static_cast<uint16_t>(ry + 6U), item_idx, icon_color, bg);

    // 5. نام آیتم با scale 2
    const uint16_t text_color = is_sel ? kColorWhite : kLabelGray;
    mc_gfx_text(64U, static_cast<uint16_t>(ry + 15U), spec.label, text_color, bg, 2U);

    // 6. فلش نfromک سمت راست با ضخامت 2 پیکسل برای همه آیتم‌ها به جز BACK (اندیس 8)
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

// رسم نوار اسکرول باریک (3 پیکسل در x=470)
static void draw_scrollbar() {
    mc_gfx_fill_rect(464U, 46U, 13U, 244U, kScreenBg);  // پاک‌سfromی نوار قدیمی
    mc_gfx_fill_rect(470U, 46U, 3U, 244U, kBarTrack);

    constexpr uint16_t thumb_h = (244U * 5U) / 9U;  // 135
    const uint16_t thumb_y = static_cast<uint16_t>(46U + (static_cast<uint16_t>(g_menu_first) * (244U - thumb_h)) / 4U);
    mc_gfx_fill_rect(470U, thumb_y, 3U, thumb_h, kAccentLine);
}

// اعمال تغییر انتخاب و به‌روزرسانی پنجره
static void apply_selection_change(uint8_t target_sel) {
    const uint8_t old_sel   = g_menu_sel;
    const uint8_t old_first = g_menu_first;
    g_menu_sel = target_sel;

    // محاسبه first جدید
    if (g_menu_sel < g_menu_first) {
        g_menu_first = g_menu_sel;
    } else if (g_menu_sel > g_menu_first + 4U) {
        g_menu_first = g_menu_sel - 4U;
    }

    mc_dbg_324_menu_sel_shown   = g_menu_sel;
    mc_dbg_325_menu_first_shown = g_menu_first;

    if (g_menu_first == old_first) {
        // تغییر فقط در همان پنجره: بfromنقاشی فوری 2 ردیف قبلی و جدید
        const uint8_t old_k = old_sel - old_first;
        const uint8_t new_k = g_menu_sel - g_menu_first;
        draw_menu_row(old_k);
        draw_menu_row(new_k);
    } else {
        // تغییر پنجره: بfromنقاشی فوری تمام 5 ردیف و نوار اسکرول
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
    g_menu_step = 0U;   // شروع نقاشی ورود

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

    // 1. بررسی انتخاب اجباری با متغیر دیباگ mc_dbg_328_menu_force (0 to 11)
    if (mc_dbg_328_menu_force != 0U) {
        const uint32_t force_val = mc_dbg_328_menu_force;
        mc_dbg_328_menu_force = 0U;

        if (force_val == 2U) {
            // برگشت اجباری به صفحه اصلی
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            return MenuResult::Back;
        } else if ((force_val >= 3U) && (force_val <= 11U)) {
            // انتخاب اجباری آیتم (مقدار - 3)
            const uint8_t target_sel = static_cast<uint8_t>(force_val - 3U);
            if (target_sel != g_menu_sel) {
                apply_selection_change(target_sel);
            }
        }
    }

    // 2. مراحل نقاشی اولیه‌ی ورود به منو (گام‌های 0 to 8)
    if (g_menu_step < 255U) {
        switch (g_menu_step) {
            case 0: // پس‌زمینه اصلی
                mc_display_fill_screen(kScreenBg);
                g_menu_step = 1U;
                return MenuResult::Stay;

            case 1: { // نوار بالا + عنوان MENU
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
            case 6: { // نقاشی ردیف k (0 to 4)
                const uint8_t k = static_cast<uint8_t>(g_menu_step - 2U);
                draw_menu_row(k);
                g_menu_step++;
                return MenuResult::Stay;
            }

            case 7: // نوار اسکرول
                draw_scrollbar();
                g_menu_step = 8U;
                return MenuResult::Stay;

            case 8: // اتمام نقاشی اولیه
                g_menu_step = 255U;
                return MenuResult::Stay;

            default:
                g_menu_step = 255U;
                return MenuResult::Stay;
        }
    }

    // 3. پردfromش کلیک‌های چرخش انکودر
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

    // 3.5 لمس (step 8.16): ضربه on ردیف = انتخاب و اینتر; کشیدن عمودی = اسکرول لیست
    bool touch_enter = false;
    {
        const TouchGesture tg = mc_ui_touch_poll();
        const bool in_list = (tg.y >= 46U) && (tg.y < 296U);   // ناحیه 5 ردیف (هر ردیف 50 پیکسل from y=46)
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
            // کشیدن به بالا = لیست به آخر می‌رود (first = 4); کشیدن به پایین = لیست به اول می‌رود (first = 0)
            const uint8_t new_first = (tg.evt == TouchEvt::SwipeUp) ? 4U : 0U;
            if (new_first != g_menu_first) {
                g_menu_first = new_first;
                // انتخاب باید داخل پنجره دیده‌شده بماند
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

    // 4. پردfromش دکمه انکودر (اینتر)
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
            // عملکرد هر آیتم در بندهای بعدی وصل می‌شود
        }
    }

    return MenuResult::Stay;
}

}  // namespace mc
