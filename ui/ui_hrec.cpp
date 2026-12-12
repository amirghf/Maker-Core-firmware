// صفحه خطای قابل ادامه گرمایش (بند ۱۳.۴). هیچ هدر ST اینجا include نمی‌شود.
#include "ui_hrec.h"
#include "ui_home.h"
#include "ui_colors.h"
#include "ui_touch.h"
#include "../core/gfx.h"
#include "../core/text_format.h"
#include "../core/thermistor.h"
#include "../core/heater_ex.h"
#include "../core/heater_bed.h"
#include "../core/heat_recover.h"
#include "../core/encoder.h"
#include "../hal/hal_display.h"
#include "../hal/hal_buzzer.h"
#include "../hal/hal_time.h"
#include "../config/mc_config.h"

extern "C" {
extern volatile uint32_t mc_dbg_572_hrec_code;
extern volatile uint32_t mc_dbg_297_ui_fake_on;
extern volatile int32_t  mc_dbg_298_ui_fake_noz_x10;
extern volatile int32_t  mc_dbg_299_ui_fake_bed_x10;
extern volatile int32_t  mc_dbg_300_ui_fake_noz_tgt_x10;
extern volatile int32_t  mc_dbg_301_ui_fake_bed_tgt_x10;
}

namespace mc {
namespace {

constexpr uint16_t kSelBg     = mc_rgb565(24, 38, 64);
constexpr uint16_t kErrBar    = mc_rgb565(150, 25, 25);
constexpr uint16_t kErrAcc    = kAccBed;

static uint8_t  g_hrec_sel          = 0U; // 0 = CONTINUE, 1 = RESET
static uint8_t  g_hrec_step         = 0U; // گام نقاشی ورود (۰ تا ۴، ۲۵۵ = کار عادی)

static uint32_t g_cached_code       = 255U;
static char     g_shown_ex[20]      = {0};  // متن دمای نازل که الان روی صفحه است
static char     g_shown_bed[20]     = {0};  // متن دمای بستر که الان روی صفحه است
static uint32_t g_last_temp_ms      = 0U;   // زمان آخرین به‌روزرسانی دما

static const char* code_to_text(uint32_t code) {
    const ErrorCode err = static_cast<ErrorCode>(code);
    if ((err == ErrorCode::WatchHeatingEx) || (err == ErrorCode::HeaterFailedEx)) {
        return "NOZZLE DID NOT HEAT";
    }
    if ((err == ErrorCode::WatchHeatingBed) || (err == ErrorCode::HeaterFailedBed)) {
        return "BED DID NOT HEAT";
    }
    return "HEATING ERROR";
}

static void draw_info_card() {
    constexpr uint16_t bx = 14U;
    constexpr uint16_t by = 46U;
    constexpr uint16_t bw = 452U;
    constexpr uint16_t bh = 64U;

    const uint32_t code = mc_dbg_572_hrec_code;
    const char* txt = code_to_text(code);

    mc_gfx_fill_rect(bx, by, bw, bh, kCardBg);
    mc_gfx_rect(bx, by, bw, bh, kErrAcc);

    const uint16_t tw = mc_gfx_text_width(txt, 2U);
    const uint16_t tx = (tw < bw) ? static_cast<uint16_t>(bx + (bw - tw) / 2U) : static_cast<uint16_t>(bx + 6U);
    mc_gfx_text(tx, by + 12U, txt, kErrAcc, kCardBg, 2U);

    char code_str[32];
    uint16_t p = mc_fmt_text(code_str, sizeof(code_str), 0U, "ERROR CODE: ");
    (void)mc_fmt_uint(code_str, sizeof(code_str), p, code);

    const uint16_t tw2 = mc_gfx_text_width(code_str, 1U);
    const uint16_t tx2 = static_cast<uint16_t>(bx + (bw - tw2) / 2U);
    mc_gfx_text(tx2, by + 42U, code_str, kLabelGray, kCardBg, 1U);

    g_cached_code = code;
}

static void build_temp_text(char* out, uint16_t size, bool ok, int32_t cur_x10, int32_t tgt_x10) {
    uint16_t p = 0U;
    if (!ok) {
        p = mc_fmt_text(out, size, 0U, "--- / OFF");
    } else {
        const float val = static_cast<float>(cur_x10) / 10.0f;
        p = mc_fmt_float(out, size, 0U, val, 1U);
        p = mc_fmt_text(out, size, p, " / ");
        if (tgt_x10 <= 0) {
            p = mc_fmt_text(out, size, p, "OFF");
        } else {
            const uint32_t deg = static_cast<uint32_t>((tgt_x10 + 5) / 10);
            p = mc_fmt_uint(out, size, p, deg);
            p = mc_fmt_text(out, size, p, " C");
        }
    }
    while ((p < 16U) && (p + 1U < size)) {
        out[p] = ' ';
        p++;
    }
    out[p] = '\0';
}

static bool same_text(const char* a, const char* b) {
    uint16_t i = 0U;
    while ((a[i] != '\0') && (b[i] != '\0')) {
        if (a[i] != b[i]) { return false; }
        i++;
    }
    return a[i] == b[i];
}

static void copy_text(char* dst, const char* src, uint16_t size) {
    uint16_t i = 0U;
    while ((src[i] != '\0') && (i + 1U < size)) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void draw_temp_frame() {
    constexpr uint16_t bx = 14U;
    constexpr uint16_t by = 118U;
    constexpr uint16_t bw = 452U;
    constexpr uint16_t bh = 100U;

    mc_gfx_fill_rect(bx, by, bw, bh, kCardBg);
    mc_gfx_rect(bx, by, bw, bh, kCardBorder);

    mc_gfx_text(24U, by + 12U, "NOZZLE:", kLabelGray, kCardBg, 2U);
    mc_gfx_text(24U, by + 52U, "BED:", kLabelGray, kCardBg, 2U);

    g_shown_ex[0]  = '\0';
    g_shown_bed[0] = '\0';
}

static void draw_temp_values() {
    constexpr uint16_t by = 118U;

    int32_t ex_cur_x10 = 0;
    int32_t ex_tgt_x10 = 0;
    int32_t bed_cur_x10 = 0;
    int32_t bed_tgt_x10 = 0;
    bool ex_ok = false;
    bool bed_ok = false;

    if (mc_dbg_297_ui_fake_on != 0U) {
        ex_cur_x10 = mc_dbg_298_ui_fake_noz_x10;
        ex_tgt_x10 = mc_dbg_300_ui_fake_noz_tgt_x10;
        bed_cur_x10 = mc_dbg_299_ui_fake_bed_x10;
        bed_tgt_x10 = mc_dbg_301_ui_fake_bed_tgt_x10;
        ex_ok = (ex_cur_x10 != -9999);
        bed_ok = (bed_cur_x10 != -9999);
    } else {
        ex_ok = mc_temp_get_x10(AdcChannel::TempExtruder, &ex_cur_x10);
        ex_tgt_x10 = mc_heater_ex_target_x10();
        bed_ok = mc_temp_get_x10(AdcChannel::TempBed, &bed_cur_x10);
        bed_tgt_x10 = mc_heater_bed_target_x10();
    }

    char g_ex_buf[20];
    build_temp_text(g_ex_buf, sizeof(g_ex_buf), ex_ok, ex_cur_x10, ex_tgt_x10);
    if (!same_text(g_ex_buf, g_shown_ex)) {
        mc_gfx_text(160U, by + 12U, g_ex_buf, kColorWhite, kCardBg, 2U);
        copy_text(g_shown_ex, g_ex_buf, sizeof(g_shown_ex));
    }

    char g_bed_buf[20];
    build_temp_text(g_bed_buf, sizeof(g_bed_buf), bed_ok, bed_cur_x10, bed_tgt_x10);
    if (!same_text(g_bed_buf, g_shown_bed)) {
        mc_gfx_text(160U, by + 52U, g_bed_buf, kColorWhite, kCardBg, 2U);
        copy_text(g_shown_bed, g_bed_buf, sizeof(g_shown_bed));
    }
}

static void draw_buttons() {
    // 0: CONTINUE button
    {
        constexpr uint16_t bx = 50U;
        constexpr uint16_t by = 236U;
        constexpr uint16_t bw = 160U;
        constexpr uint16_t bh = 56U;

        const bool focused  = (g_hrec_sel == 0U);
        uint16_t bg_col     = focused ? kSelBg : kCardBg;
        uint16_t border_col = focused ? kAccentLine : kColorGreen;
        uint16_t fg_col     = kColorGreen;

        mc_gfx_fill_rect(bx, by, bw, bh, bg_col);
        mc_gfx_rect(bx, by, bw, bh, border_col);
        if (focused) {
            mc_gfx_rect(static_cast<uint16_t>(bx + 1U), static_cast<uint16_t>(by + 1U),
                        static_cast<uint16_t>(bw - 2U), static_cast<uint16_t>(bh - 2U), border_col);
        }

        const uint16_t tw = mc_gfx_text_width("CONTINUE", 2U);
        const uint16_t tx = static_cast<uint16_t>(bx + (bw - tw) / 2U);
        const uint16_t ty = static_cast<uint16_t>(by + (bh - 16U) / 2U);
        mc_gfx_text(tx, ty, "CONTINUE", fg_col, bg_col, 2U);
    }

    // 1: RESET button
    {
        constexpr uint16_t bx = 270U;
        constexpr uint16_t by = 236U;
        constexpr uint16_t bw = 160U;
        constexpr uint16_t bh = 56U;

        const bool focused  = (g_hrec_sel == 1U);
        uint16_t bg_col     = focused ? mc_rgb565(50, 10, 10) : kCardBg;
        uint16_t border_col = focused ? kColorRed : kCardBorder;
        uint16_t fg_col     = kColorRed;

        mc_gfx_fill_rect(bx, by, bw, bh, bg_col);
        mc_gfx_rect(bx, by, bw, bh, border_col);
        if (focused) {
            mc_gfx_rect(static_cast<uint16_t>(bx + 1U), static_cast<uint16_t>(by + 1U),
                        static_cast<uint16_t>(bw - 2U), static_cast<uint16_t>(bh - 2U), border_col);
        }

        const uint16_t tw = mc_gfx_text_width("RESET", 2U);
        const uint16_t tx = static_cast<uint16_t>(bx + (bw - tw) / 2U);
        const uint16_t ty = static_cast<uint16_t>(by + (bh - 16U) / 2U);
        mc_gfx_text(tx, ty, "RESET", fg_col, bg_col, 2U);
    }
}

}  // namespace

void mc_ui_hrec_open() {
    g_hrec_sel          = 0U; // پیش‌فرض CONTINUE
    g_hrec_step         = 0U;

    g_cached_code       = 255U;
    g_shown_ex[0]       = '\0';
    g_shown_bed[0]      = '\0';
    g_last_temp_ms      = 0U;

    (void)mc_encoder_take_clicks();
    (void)mc_encoder_take_press();
    mc_ui_touch_reset();
}

HrecUiResult mc_ui_hrec_poll() {
    if (g_hrec_step < 255U) {
        switch (g_hrec_step) {
            case 0:
                mc_display_fill_screen(kScreenBg);
                g_hrec_step = 1U;
                return HrecUiResult::Stay;

            case 1: {
                mc_gfx_fill_rect(0U, 0U, 480U, 36U, kErrBar);
                mc_gfx_fill_rect(0U, 36U, 480U, 2U, kErrAcc);
                const uint16_t tw = mc_gfx_text_width("HEATING ERROR", 2U);
                const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
                mc_gfx_text(tx, 10U, "HEATING ERROR", kColorWhite, kErrBar, 2U);
                g_hrec_step = 2U;
                return HrecUiResult::Stay;
            }

            case 2:
                draw_info_card();
                g_hrec_step = 3U;
                return HrecUiResult::Stay;

            case 3:
                draw_temp_frame();
                draw_temp_values();
                g_last_temp_ms = mc_millis();
                g_hrec_step = 4U;
                return HrecUiResult::Stay;

            case 4:
                draw_buttons();
                g_hrec_step = 255U;
                return HrecUiResult::Stay;

            default:
                g_hrec_step = 255U;
                return HrecUiResult::Stay;
        }
    }

    // ۱) ورودی لمس
    bool touch_enter = false;
    {
        const TouchGesture tg = mc_ui_touch_poll();
        if (tg.evt == TouchEvt::Tap) {
            if (mc_ui_touch_in_rect(tg.x, tg.y, 50U, 236U, 160U, 56U)) { // CONTINUE
                mc_ui_touch_accept(82U);
                g_hrec_sel = 0U;
                touch_enter = true;
            } else if (mc_ui_touch_in_rect(tg.x, tg.y, 270U, 236U, 160U, 56U)) { // RESET
                mc_ui_touch_accept(83U);
                g_hrec_sel = 1U;
                touch_enter = true;
            }
        }
    }

    // ۲) ورودی انکودر
    const int32_t clicks = mc_encoder_take_clicks();
    if (clicks != 0) {
        g_hrec_sel = (g_hrec_sel == 0U) ? 1U : 0U;
        draw_buttons();
    }

    const bool enc_enter = mc_encoder_take_press();
    if (touch_enter || enc_enter) {
        if (g_hrec_sel == 0U) {
            mc_hrec_continue();
            mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
        } else {
            mc_hrec_reset_request();
            mc_buzzer_click(MC_UI_REFUSE_BEEP_MS);
        }
    }

    // ۳) به‌روزرسانی زنده
    if (mc_dbg_572_hrec_code != g_cached_code) {
        draw_info_card();
    }

    if (mc_time_elapsed_ms(g_last_temp_ms, MC_HREC_UI_TEMP_MS)) {
        g_last_temp_ms = mc_millis();
        draw_temp_values();
    }

    return HrecUiResult::Stay;
}

}  // namespace mc
