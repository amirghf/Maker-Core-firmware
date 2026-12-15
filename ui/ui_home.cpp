// UI HOME screen (step 8.2).
// No ST headers included here.
#include "ui_home.h"
#include "ui_colors.h"
#include "ui_icons.h"
#include "ui_menu.h"
#include "ui_move.h"
#include "ui_extruder.h"
#include "ui_bed.h"
#include "ui_sensors.h"
#include "ui_sd.h"
#include "ui_otg.h"
#include "ui_about.h"
#include "ui_display.h"
#include "ui_filchg.h"
#include "ui_hrec.h"
#include "ui_msg.h"
#include "ui_tcal.h"
#include "ui_touch.h"
#include "ui_screen.h"
#include <string.h>
#include "../core/gfx.h"
#include "../core/text_format.h"
#include "../core/thermistor.h"
#include "../core/heater_ex.h"
#include "../core/filament_change.h"
#include "../core/heat_recover.h"
#include "../core/sd_print.h"
#include "../core/print_ctrl.h"
#include "../core/keys.h"
#include "../hal/hal_fs.h"
#include "../core/heater_bed.h"
#include "../core/machine_state.h"
#include "../core/output_pwm.h"
#include "../core/error.h"
#include "../core/log.h"
#include "../core/touch_input.h"
#include "../core/touch_cal_store.h"
#include "../core/disp_settings.h"
#include "../core/settings_boot.h"
#include "../config/mc_version.h"
#include "../core/command_queue.h"
#include "../core/quick_stop.h"
#include "../core/step_gen.h"
#include "../hal/hal_stepper.h"
#include "../hal/hal_display.h"
#include "../hal/hal_time.h"
#include "../hal/hal_buzzer.h"
#include "../hal/hal_board.h"
#include "../core/encoder.h"


//  with (CubeIDE Live Expressions)
extern "C" {
volatile uint32_t mc_dbg_293_ui_request         = 0;  // Write-only.  1 and HOME screen andwith  ‌and (and dwell) and and 0 ‌and
volatile uint32_t mc_dbg_294_ui_state           = 0;  // Read-only. and UI (0 and‌failed, 1  splash, 2 dwell, 3   , 4  , 5 disabled)
volatile uint32_t mc_dbg_295_ui_draw_cnt        = 0;  // Read-only. Count of ‌  and    from and‌
volatile uint32_t mc_dbg_296_ui_max_tick_us     = 0;  // Read-only.    with  mc_ui_poll (and)
volatile uint32_t mc_dbg_297_ui_fake_on         = 0;  // Write-only. 1 = values  ,  and and to‌ and
volatile int32_t  mc_dbg_298_ui_fake_noz_x10     = 0;  // Write-only.   andin ×10 ( and fake and ). -9999 = and 
volatile int32_t  mc_dbg_299_ui_fake_bed_x10     = 0;  // Write-only.    ×10. -9999 = and 
volatile int32_t  mc_dbg_300_ui_fake_noz_tgt_x10 = 0;  // Write-only.  andin ×10
volatile int32_t  mc_dbg_301_ui_fake_bed_tgt_x10 = 0;  // Write-only.   ×10
volatile uint32_t mc_dbg_302_ui_fake_status     = 0;  // Write-only. 0 = and, 1 = READY, 2 = BUSY, 3 = KILLED, 4 = PRINTING, 5 = PAUSED ( , with fake)
volatile uint32_t mc_dbg_303_ui_fake_media      = 0;  // Write-only.  0 = SD,  1 = OTG ( and fake and )
volatile uint32_t mc_dbg_304_ui_fake_fan_pct    = 0;  // Write-only. in  0 to 100 ( and fake and )
volatile uint32_t mc_dbg_305_ui_fake_axis_en    = 0;  // Write-only.  0 to 3 = X, Y, Z, E ( and fake and )
volatile uint32_t mc_dbg_306_ui_media_shown     = 0;  // Read-only.  0 = SD andand,  1 = OTG andand
volatile uint32_t mc_dbg_307_ui_fake_axis_dir   = 0;  // Write-only.  0 to 3 =  X, Y, Z, E (1 = positive, 0 = negative).  and fake and 
volatile uint32_t mc_dbg_308_ui_dir_shown        = 0;  // Read-only.  0 to 3 =  that now for X, Y, Z, E show  ‌and (1 = positive)
volatile uint32_t mc_dbg_311_ui_fake_src         = 0;  // Write-only. 0 = and, 1 = USB, 2 = USB OTG, 3 = SD CARD.  and fake and 
volatile uint32_t mc_dbg_312_ui_src_shown        = 0;  // Read-only.  source that now show  ‌and (1 to 3)
volatile uint32_t mc_dbg_318_ui_axis_white_shown = 0;  // Read-only.  0 to 3 = and X, Y, Z, E now  () show  ‌and
volatile uint32_t mc_dbg_319_ui_sel_shown        = 0;  // Read-only. index neither‌ that now   (0 = START, 1 = PAUSE, 2 = STOP, 3 = RESET, 4 = and)
volatile uint32_t mc_dbg_320_ui_enter_cnt        = 0;  // Read-only. Count of   button andin () in HOME screen
volatile uint32_t mc_dbg_321_ui_enter_idx        = 255; // Read-only. index neither in   (255 = and failed)
volatile uint32_t mc_dbg_322_ui_sel_force        = 0;  // Write-only. 0 = no effect; 1 to 5 = neither (value - 1)  select  and and 0 ‌and
volatile uint32_t mc_dbg_323_ui_page             = 0;  // Read-only. 0 = HOME screen, 1 = and, 2 = move, 3 = andin, 4 = , 5 = and, 6 = SD CARD, 7 = USB OTG, 8 = ABOUT, 9 = TOUCH CAL, 10 = DISPLAY, 11 = FILAMENT CHANGE
volatile uint32_t mc_dbg_359_ui_fake_print_pct  = 0;  // Write-only. in  print, 0 to 100 ( and fake and ) (step 8.6)
volatile uint32_t mc_dbg_409_home_act_en        = 1;  // Write-only: 0 = buttons START and PAUSE and STOP and RESET   ‌ (default 1)
volatile uint32_t mc_dbg_410_home_act_cnt       = 0;  // Read-only: Count of times buttons executed action
volatile uint32_t mc_dbg_411_home_act_last      = 255; // Read-only: Last successful button index (0 = START, 1 = PAUSE, 2 = STOP, 3 = RESET; 255 = and failed)
volatile uint32_t mc_dbg_412_home_act_refused   = 0;  // Read-only: Count of times button refused
volatile uint32_t mc_dbg_413_home_refuse_reason = 0;  // Read-only: last refuse reason
volatile uint32_t mc_dbg_414_home_reset_dry    = 0;  // Write-only: 1 = button RESET    ‌ and  ‌ beeps
volatile uint32_t mc_dbg_415_home_moving_mask  = 0;  // Read-only:  0 to 3 = move and (or fake) and X, Y, Z, E
volatile uint32_t mc_dbg_416_home_fake_move    = 0;  // Write-only:  0 to 3 = move  X, Y, Z, E
volatile uint32_t mc_dbg_544_home_title_mode   = 0U; // Read-only: and and with: 0  machine, 1  file
volatile uint32_t mc_dbg_545_home_pct_shown     = 0U; // Read-only:  in ‌ in HOME screen
//  with screen TOUCH CAL (mc_dbg_362/370/371)   « define in file »
// in ui_tcal.cpp  ‌and and show in ui_tcal.h .
}

namespace mc {
bool g_enc_pressed_at_boot = false;

namespace {

constexpr uint16_t kScreenBg            = mc_rgb565(8, 10, 16);       // ‌neither  screen
constexpr uint16_t kTopBarBg            = mc_rgb565(16, 44, 104);     // and with
constexpr uint16_t kAccentLine          = mc_rgb565(0, 200, 230);     // Line below top bar
constexpr uint16_t kCardBg              = mc_rgb565(22, 27, 38);      // ‌neither ‌ and buttons
constexpr uint16_t kCardBorder          = mc_rgb565(48, 58, 80);      // Cards border
constexpr uint16_t kBarTrack            = mc_rgb565(44, 52, 70);      // Progress bar track
constexpr uint16_t kBtnBg               = mc_rgb565(10, 30, 70);      // MENU button background
constexpr uint16_t kBtnBorder           = mc_rgb565(60, 110, 200);    // MENU button border
constexpr uint16_t kAccNozzle           = mc_rgb565(255, 120, 30);    // Extruder accent color
constexpr uint16_t kAccFan              = mc_rgb565(0, 200, 230);     // Fan accent color
constexpr uint16_t kAccBed              = mc_rgb565(240, 70, 70);     // Bed accent color
constexpr uint16_t kIconBody            = mc_rgb565(120, 135, 165);   // Icon body
constexpr uint16_t kFanBody             = mc_rgb565(46, 58, 82);      // Fan icon frame body
constexpr uint16_t kFanDisk             = mc_rgb565(10, 18, 28);      // Fan icon inner disk
constexpr uint16_t kAxisX               = mc_rgb565(255, 80, 80);     //  and X
constexpr uint16_t kAxisY               = mc_rgb565(80, 220, 120);    //  and Y
constexpr uint16_t kAxisZ               = mc_rgb565(90, 150, 255);    //  and Z
constexpr uint16_t kAxisE               = mc_rgb565(255, 200, 60);    //  and E

constexpr uint16_t kActiveBorder        = mc_rgb565(200, 205, 215);   // border and 
constexpr uint16_t kAxisXDark           = mc_rgb565(200, 30, 30);     //  X dark on ‌neither 
constexpr uint16_t kAxisYDark           = mc_rgb565(20, 150, 70);     //  Y dark on ‌neither 
constexpr uint16_t kAxisZDark           = mc_rgb565(30, 90, 210);     //  Z dark on ‌neither 
constexpr uint16_t kAxisEDark           = mc_rgb565(190, 130, 0);     //  E dark on ‌neither 
constexpr uint16_t kActiveStatus        = mc_rgb565(0, 120, 50);      // text ON dark on ‌neither 
constexpr uint16_t kAxisPosDark         = mc_rgb565(20, 24, 34);      //  value and and and and   (and )
constexpr uint16_t kDirDimInact         = mc_rgb565(60, 70, 90);      // USB / arrow ‌ on ‌neither to
constexpr uint16_t kDirDimActive        = mc_rgb565(190, 196, 208);   // USB / arrow ‌ on ‌neither 
constexpr uint16_t kDirPosActive        = mc_rgb565(0, 170, 60);      // USB / arrow filled  positive
constexpr uint16_t kDirNegActive        = mc_rgb565(240, 120, 0);     // USB / arrow filled  negative

constexpr uint16_t kIconOff             = mc_rgb565(100, 120, 160);   // and SD/OTG and disabled 
constexpr uint16_t kCoolBlue            = mc_rgb565(100, 180, 255);   //  COOL
constexpr uint16_t kCyanPrint           = mc_rgb565(0, 220, 220);     //  PRINTING
constexpr uint16_t kLabelGray           = mc_rgb565(180, 180, 180);
constexpr uint16_t kDividerGray         = mc_rgb565(80, 80, 80);
constexpr uint16_t kYellowBusy          = mc_rgb565(255, 220, 0);
constexpr uint16_t kOrangeTgt           = mc_rgb565(255, 140, 0);

struct OptionRect {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
    uint16_t bg_color;
};

static const OptionRect kOptionRects[5] = {
    {   8U, 236U, 110U, 56U, kScreenBg },  // 0: and
    { 126U, 236U, 110U, 56U, kScreenBg },  // 1: dwell
    { 244U, 236U, 110U, 56U, kScreenBg },  // 2: and
    { 362U, 236U, 110U, 56U, kScreenBg },  // 3: 
    { 432U,   4U,  40U, 28U, kTopBarBg }   // 4: and
};

static void draw_option_highlight(uint8_t opt_idx, uint16_t color) {
    if (opt_idx >= 5U) { return; }
    const OptionRect& opt = kOptionRects[opt_idx];
    const uint16_t fx = static_cast<uint16_t>(opt.x - 2U);
    const uint16_t fy = static_cast<uint16_t>(opt.y - 2U);
    const uint16_t fw = static_cast<uint16_t>(opt.w + 4U);

    // with  (2 pixel)
    mc_gfx_fill_rect(fx, fy, fw, 2U, color);
    //   (2 pixel)
    mc_gfx_fill_rect(fx, static_cast<uint16_t>(opt.y + opt.h), fw, 2U, color);
    // left  (2 pixel)
    mc_gfx_fill_rect(fx, opt.y, 2U, opt.h, color);
    //   (2 pixel)
    mc_gfx_fill_rect(static_cast<uint16_t>(opt.x + opt.w), opt.y, 2U, opt.h, color);
}

struct FieldSpec {
    uint16_t x;
    uint16_t y;
    uint8_t  width;   // Count of 
    uint8_t  scale;
    uint16_t bg_color;
};

constexpr uint8_t kFieldCount = 25U;

static const FieldSpec kFields[kFieldCount] = {
    {  10U,   6U,  0U, 0U, kTopBarBg },  //  0: and SD
    {  46U,   6U,  0U, 0U, kTopBarBg },  //  1: and USB
    {  54U,  68U,  5U, 2U, kCardBg },    //  2: and andin
    {  16U,  90U,  5U, 2U, kCardBg },    //  3:   andin
    {  90U,  90U,  3U, 2U, kCardBg },    //  4:   andin
    {  16U, 110U,  0U, 0U, kCardBg },    //  5: and  andin
    { 211U,  68U,  5U, 2U, kCardBg },    //  6: and 
    { 235U,  84U,  4U, 3U, kCardBg },    //  7: in  (‌)
    { 173U, 110U,  0U, 0U, kCardBg },    //  8: and  
    { 368U,  68U,  5U, 2U, kCardBg },    //  9: and 
    { 330U,  90U,  5U, 2U, kCardBg },    // 10:   
    { 404U,  90U,  3U, 2U, kCardBg },    // 11:   
    { 330U, 110U,  0U, 0U, kCardBg },    // 12: and  
    {  40U, 140U,  3U, 2U, kCardBg },    // 13: and and X
    { 158U, 140U,  3U, 2U, kCardBg },    // 14: and and Y
    { 276U, 140U,  3U, 2U, kCardBg },    // 15: and and Z
    { 394U, 140U,  3U, 2U, kCardBg },    // 16: and and E
    {  16U, 166U,  8U, 2U, kCardBg },    // 17: and and X
    { 134U, 166U,  8U, 2U, kCardBg },    // 18: and and Y
    { 252U, 166U,  8U, 2U, kCardBg },    // 19: and and Z
    { 370U, 166U,  8U, 2U, kCardBg },    // 20: and and E
    { 126U, 204U, 10U, 2U, kCardBg },    // 21: text and filled
    { 366U, 204U,  7U, 2U, kCardBg },    // 22: text source entry
    {   8U, 302U,  0U, 0U, kScreenBg },  // 23: and  print
    { 416U, 299U,  4U, 2U, kScreenBg }   // 24: in  print
};

struct FieldCache {
    char     text[16];
    uint16_t fg_color;
    uint8_t  state;
    bool     dirty;
};

static FieldCache g_field_cache[kFieldCount];
static uint32_t   g_splash_hold_start_ms = 0U;
static uint8_t    g_static_frame_step    = 0U;
static uint8_t    g_current_field_idx    = 0U;

static bool     g_home_msg_shown    = false;   // Refuse reason message in place of top bar title
static uint32_t g_home_msg_start_ms = 0U;      // Message display start time

static uint32_t g_last_emitted[4]   = { 0U, 0U, 0U, 0U };
static uint32_t g_last_motion_ms[4] = { 0U, 0U, 0U, 0U };
static bool     g_axis_moving[4]    = { false, false, false, false };

constexpr uint16_t kExLetterDx = 4U;
constexpr uint16_t kExStatusDx = 44U;

static void draw_home_title() {
    mc_gfx_fill_rect(75U, 0U, 350U, 36U, kTopBarBg);
    const SdPrintState state = mc_sdprint_state();
    if ((state == SdPrintState::Selected) || (state == SdPrintState::Printing) || (state == SdPrintState::Paused)) {
        const char* fname = mc_sdprint_name();
        char disp_title[MC_UI_FNAME_TITLE_MAX + 1U];
        uint16_t i = 0U;
        while ((fname[i] != '\0') && (i < MC_UI_FNAME_TITLE_MAX)) {
            disp_title[i] = fname[i];
            i++;
        }
        disp_title[i] = '\0';
        const uint16_t tw = mc_gfx_text_width(disp_title, 2U);
        const uint16_t nx = (tw < 350U) ? static_cast<uint16_t>(75U + (350U - tw) / 2U) : 75U;
        mc_gfx_text(nx, 10U, disp_title, kColorWhite, kTopBarBg, 2U);
        mc_dbg_544_home_title_mode = 1U;
    } else {
        char dev_name[25];
        mc_fmt_text(dev_name, sizeof(dev_name), 0U, MC_DEVICE_NAME);
        const uint16_t tw = mc_gfx_text_width(dev_name, 2U);
        const uint16_t nx = (tw < 480U) ? static_cast<uint16_t>((480U - tw) / 2U) : 0U;
        mc_gfx_text(nx, 10U, dev_name, kColorWhite, kTopBarBg, 2U);
        mc_dbg_544_home_title_mode = 0U;
    }
}

// step 8.16: Refuse reason message in top bar title and loud beep
static void home_refuse_feedback(uint32_t reason) {
    const char* txt = "REFUSED";
    switch (reason) {
        case 2U:  txt = "KILLED";           break;
        case 3U:  txt = "FAKE MODE ON";     break;
        case 4U:  txt = "BUTTONS DISABLED"; break;
        case 6U:  txt = "SENSOR ERROR";     break; // step 13.5
        case 7U:  txt = "NO FILAMENT";      break; // step 13.5
        case 8U:  txt = "QUEUE ERROR";      break;
        case 9U:  txt = "NO FILE";          break;
        case 10U: txt = "FILAMENT CHANGE";  break;
        case 11U: txt = "ALREADY PRINTING"; break;
        case 12U: txt = "NOT PRINTING";     break;
        case 13U: txt = "START FAILED";     break;
        default: break;
    }
    mc_gfx_fill_rect(75U, 0U, 350U, 36U, kTopBarBg);
    const uint16_t tw = mc_gfx_text_width(txt, 2U);
    const uint16_t tx = static_cast<uint16_t>((480U - tw) / 2U);
    mc_gfx_text(tx, 10U, txt, kOrangeTgt, kTopBarBg, 2U);
    g_home_msg_shown    = true;
    g_home_msg_start_ms = mc_millis();
    mc_buzzer_click(MC_UI_REFUSE_BEEP_MS);
}

//  from MC_UI_HOME_MSG_MS ‌ and   ‌
static void home_msg_poll() {
    if (g_home_msg_shown && ((mc_millis() - g_home_msg_start_ms) >= static_cast<uint32_t>(MC_UI_HOME_MSG_MS))) {
        g_home_msg_shown = false;
        draw_home_title();
    }
}

static void home_note_refuse(uint32_t reason) {
    mc_dbg_412_home_act_refused   = mc_dbg_412_home_act_refused + 1U;
    mc_dbg_413_home_refuse_reason = reason;
    home_refuse_feedback(reason);
}

static void home_note_ok(uint8_t idx) {
    mc_dbg_410_home_act_cnt       = mc_dbg_410_home_act_cnt + 1U;
    mc_dbg_411_home_act_last      = idx;
    mc_dbg_413_home_refuse_reason = 0U;
}

static uint32_t pctl_res_to_home_reason(PctlResult res, uint8_t idx) {
    switch (res) {
        case PctlResult::Killed:      return 2U;
        case PctlResult::NoFile:      return 9U;
        case PctlResult::FilChange:   return 10U;
        case PctlResult::WrongState:  return (idx == 0U) ? 11U : 12U;
        case PctlResult::StartFailed: return 13U;
        case PctlResult::PrepSensor:  return 6U; // step 13.5: SENSOR ERROR
        case PctlResult::NoFilament:  return 7U; // step 13.5: NO FILAMENT
        default:                      return 0U;
    }
}

static void home_run_action(uint8_t idx) {
    if (idx > 3U) { return; }

    if (mc_dbg_297_ui_fake_on != 0U) {
        home_note_refuse(3U);
        return;
    }
    if (mc_dbg_409_home_act_en == 0U) {
        home_note_refuse(4U);
        return;
    }
    if ((idx <= 2U) && mc_is_killed()) {
        home_note_refuse(2U);
        return;
    }

    if (idx == 0U) { // START button
        const PctlResult res = mc_pctl_start(PctlFrom::Screen);
        if (res == PctlResult::Ok) {
            home_note_ok(0U);
        } else {
            home_note_refuse(pctl_res_to_home_reason(res, 0U));
        }
    } else if (idx == 1U) { // PAUSE button
        const PctlResult res = mc_pctl_pause(PctlFrom::Screen);
        if (res == PctlResult::Ok) {
            home_note_ok(1U);
        } else {
            home_note_refuse(pctl_res_to_home_reason(res, 1U));
        }
    } else if (idx == 2U) { // STOP button
        const PctlResult res = mc_pctl_stop(PctlFrom::Screen);
        if (res == PctlResult::Ok) {
            home_note_ok(2U);
        } else {
            home_note_refuse(pctl_res_to_home_reason(res, 2U));
        }
    } else if (idx == 3U) { // RESET button
        if (mc_dbg_414_home_reset_dry != 0U) {
            home_note_ok(3U);
            mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
        } else {
            home_note_ok(3U);
            mc_system_reset();
        }
    }
}

static void home_axis_motion_poll() {
    const uint32_t now_ms = mc_millis();
    const bool fake = (mc_dbg_297_ui_fake_on != 0U);

    for (uint8_t a = 0U; a < 4U; ++a) {
        const StepAxis axis = static_cast<StepAxis>(a);
        const uint32_t emitted = mc_stepgen_axis_emitted(axis);
        if (emitted != g_last_emitted[a]) {
            g_last_emitted[a] = emitted;
            g_last_motion_ms[a] = now_ms;
        }

        bool is_moving = false;
        if (fake) {
            is_moving = ((mc_dbg_416_home_fake_move >> a) & 1U) != 0U;
        } else {
            is_moving = mc_stepgen_busy() &&
                        ((now_ms - g_last_motion_ms[a]) < static_cast<uint32_t>(MC_UI_HOME_MOVE_HOLD_MS));
        }

        if (is_moving != g_axis_moving[a]) {
            g_axis_moving[a] = is_moving;
            g_field_cache[13U + a].dirty = true;
            g_current_field_idx = static_cast<uint8_t>(13U + a);
        }

        if (is_moving) {
            mc_dbg_415_home_moving_mask |= (1U << a);
        } else {
            mc_dbg_415_home_moving_mask &= ~(1U << a);
        }
    }
}

static bool media_sd_present() {
    return mc_fs_is_mounted(FsVolume::Sd);
}

static bool media_otg_present() {
    return mc_fs_is_mounted(FsVolume::Usb);
}

static uint32_t input_source_real() {
    const SdPrintState state = mc_sdprint_state();
    if ((state == SdPrintState::Selected) || (state == SdPrintState::Printing) || (state == SdPrintState::Paused)) {
        return (mc_sdprint_volume() == FsVolume::Sd) ? 3U : 2U; // 3 = SD CARD, 2 = USB OTG
    }
    return 1U; // 1 = Host (USART)
}

static uint32_t print_pct_real() {
    const SdPrintState state = mc_sdprint_state();
    if ((state == SdPrintState::Printing) || (state == SdPrintState::Paused)) {
        return mc_sdprint_percent();
    }
    return 0U;
}

//   and  and (with with from  fake)
static bool is_axis_enabled(uint8_t axis_idx) {
    const bool fake = (mc_dbg_297_ui_fake_on != 0U);
    if (fake) {
        return (mc_dbg_305_ui_fake_axis_en & (1U << axis_idx)) != 0U;
    }
    return mc_stepper_is_enabled(static_cast<StepAxis>(axis_idx));
}

// filled  text to   with  (space)
void pad_and_copy(char* dst, uint16_t cap, const char* src, uint8_t target_width) {
    uint16_t pos = 0U;
    while ((src[pos] != '\0') && (pos < target_width) && (pos + 1U < cap)) {
        dst[pos] = src[pos];
        pos++;
    }
    while ((pos < target_width) && (pos + 1U < cap)) {
        dst[pos] = ' ';
        pos++;
    }
    dst[pos] = '\0';
}

// ‌  text in  target_width with  (space)
void right_and_copy(char* dst, uint16_t cap, const char* src, uint8_t target_width) {
    uint16_t len = 0U;
    while ((src[len] != '\0') && (len < target_width)) {
        len++;
    }
    const uint8_t pad_len = (target_width > len) ? static_cast<uint8_t>(target_width - len) : 0U;

    uint16_t pos = 0U;
    for (uint8_t i = 0U; (i < pad_len) && (pos + 1U < cap); ++i) {
        dst[pos++] = ' ';
    }
    for (uint16_t i = 0U; (i < len) && (pos + 1U < cap); ++i) {
        dst[pos++] = src[i];
    }
    dst[pos] = '\0';
}

// and text and   text
void format_field(uint8_t idx, char* out_buf, uint16_t cap, uint16_t& out_fg) {
    char raw[16];
    raw[0] = '\0';

    const bool fake = (mc_dbg_297_ui_fake_on != 0U);
    const FieldSpec& spec = kFields[idx];

    switch (idx) {
        case 2: { // and andin
            int32_t cur_x10 = 0;
            int32_t tgt_x10 = 0;
            bool sensor_ok = false;
            if (fake) {
                cur_x10 = mc_dbg_298_ui_fake_noz_x10;
                tgt_x10 = mc_dbg_300_ui_fake_noz_tgt_x10;
                sensor_ok = (cur_x10 != -9999);
            } else {
                sensor_ok = mc_temp_get_x10(AdcChannel::TempExtruder, &cur_x10);
                tgt_x10 = mc_heater_ex_target_x10();
            }

            if (!sensor_ok) {
                mc_fmt_text(raw, sizeof(raw), 0U, "ERR");
                out_fg = kColorRed;
            } else if (tgt_x10 <= 0) {
                mc_fmt_text(raw, sizeof(raw), 0U, "OFF");
                out_fg = kLabelGray;
            } else if (cur_x10 < tgt_x10 - MC_UI_TEMP_NEAR_X10) {
                mc_fmt_text(raw, sizeof(raw), 0U, "HEAT");
                out_fg = kOrangeTgt;
            } else if (cur_x10 > tgt_x10 + MC_UI_TEMP_NEAR_X10) {
                mc_fmt_text(raw, sizeof(raw), 0U, "COOL");
                out_fg = kCoolBlue;
            } else {
                mc_fmt_text(raw, sizeof(raw), 0U, "READY");
                out_fg = kColorGreen;
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 3: { //   andin
            if (fake) {
                if (mc_dbg_298_ui_fake_noz_x10 == -9999) {
                    mc_fmt_text(raw, sizeof(raw), 0U, "---");
                    out_fg = kColorRed;
                } else {
                    const float val = static_cast<float>(mc_dbg_298_ui_fake_noz_x10) / 10.0f;
                    mc_fmt_float(raw, sizeof(raw), 0U, val, 1U);
                    out_fg = kColorWhite;
                }
            } else {
                int32_t t_x10 = 0;
                if (mc_temp_get_x10(AdcChannel::TempExtruder, &t_x10)) {
                    const float val = static_cast<float>(t_x10) / 10.0f;
                    mc_fmt_float(raw, sizeof(raw), 0U, val, 1U);
                    out_fg = kColorWhite;
                } else {
                    mc_fmt_text(raw, sizeof(raw), 0U, "---");
                    out_fg = kColorRed;
                }
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 4: { //  andin
            const int32_t tgt_x10 = fake ? mc_dbg_300_ui_fake_noz_tgt_x10 : mc_heater_ex_target_x10();
            if (tgt_x10 <= 0) {
                mc_fmt_text(raw, sizeof(raw), 0U, "0");
                out_fg = kLabelGray;
            } else {
                const uint32_t deg = static_cast<uint32_t>((tgt_x10 + 5) / 10);
                mc_fmt_uint(raw, sizeof(raw), 0U, deg);
                out_fg = kOrangeTgt;
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 6: { // and 
            uint32_t pct = 0U;
            if (fake) {
                pct = (mc_dbg_304_ui_fake_fan_pct > 100U) ? 100U : mc_dbg_304_ui_fake_fan_pct;
            } else {
                pct = static_cast<uint32_t>((mc_fan_get() * 100U + 127U) / 255U);
            }
            if (pct == 0U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "OFF");
                out_fg = kLabelGray;
            } else {
                mc_fmt_text(raw, sizeof(raw), 0U, "ON");
                out_fg = kColorGreen;
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 7: { // in  (‌)
            uint32_t pct = 0U;
            if (fake) {
                pct = (mc_dbg_304_ui_fake_fan_pct > 100U) ? 100U : mc_dbg_304_ui_fake_fan_pct;
            } else {
                pct = static_cast<uint32_t>((mc_fan_get() * 100U + 127U) / 255U);
            }
            const uint16_t pos = mc_fmt_uint(raw, sizeof(raw), 0U, pct);
            if (pos < sizeof(raw) - 1U) {
                raw[pos] = '%';
                raw[pos + 1U] = '\0';
            }
            out_fg = (pct == 0U) ? kLabelGray : kColorWhite;
            right_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 9: { // and 
            int32_t cur_x10 = 0;
            int32_t tgt_x10 = 0;
            bool sensor_ok = false;
            if (fake) {
                cur_x10 = mc_dbg_299_ui_fake_bed_x10;
                tgt_x10 = mc_dbg_301_ui_fake_bed_tgt_x10;
                sensor_ok = (cur_x10 != -9999);
            } else {
                sensor_ok = mc_temp_get_x10(AdcChannel::TempBed, &cur_x10);
                tgt_x10 = mc_heater_bed_target_x10();
            }

            if (!sensor_ok) {
                mc_fmt_text(raw, sizeof(raw), 0U, "ERR");
                out_fg = kColorRed;
            } else if (tgt_x10 <= 0) {
                mc_fmt_text(raw, sizeof(raw), 0U, "OFF");
                out_fg = kLabelGray;
            } else if (cur_x10 < tgt_x10 - MC_UI_TEMP_NEAR_X10) {
                mc_fmt_text(raw, sizeof(raw), 0U, "HEAT");
                out_fg = kOrangeTgt;
            } else if (cur_x10 > tgt_x10 + MC_UI_TEMP_NEAR_X10) {
                mc_fmt_text(raw, sizeof(raw), 0U, "COOL");
                out_fg = kCoolBlue;
            } else {
                mc_fmt_text(raw, sizeof(raw), 0U, "READY");
                out_fg = kColorGreen;
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 10: { //   
            if (fake) {
                if (mc_dbg_299_ui_fake_bed_x10 == -9999) {
                    mc_fmt_text(raw, sizeof(raw), 0U, "---");
                    out_fg = kColorRed;
                } else {
                    const float val = static_cast<float>(mc_dbg_299_ui_fake_bed_x10) / 10.0f;
                    mc_fmt_float(raw, sizeof(raw), 0U, val, 1U);
                    out_fg = kColorWhite;
                }
            } else {
                int32_t t_x10 = 0;
                if (mc_temp_get_x10(AdcChannel::TempBed, &t_x10)) {
                    const float val = static_cast<float>(t_x10) / 10.0f;
                    mc_fmt_float(raw, sizeof(raw), 0U, val, 1U);
                    out_fg = kColorWhite;
                } else {
                    mc_fmt_text(raw, sizeof(raw), 0U, "---");
                    out_fg = kColorRed;
                }
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 11: { //  
            const int32_t tgt_x10 = fake ? mc_dbg_301_ui_fake_bed_tgt_x10 : mc_heater_bed_target_x10();
            if (tgt_x10 <= 0) {
                mc_fmt_text(raw, sizeof(raw), 0U, "0");
                out_fg = kLabelGray;
            } else {
                const uint32_t deg = static_cast<uint32_t>((tgt_x10 + 5) / 10);
                mc_fmt_uint(raw, sizeof(raw), 0U, deg);
                out_fg = kOrangeTgt;
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 17:
        case 18:
        case 19:
        case 20: { // and and X, Y, Z, E
            const uint8_t axis_code = idx - 17U;
            const float pos = mc_position_get(axis_code);
            const bool enabled = is_axis_enabled(axis_code);

            mc_fmt_float(raw, sizeof(raw), 0U, pos, 2U);
            out_fg = enabled ? kAxisPosDark : kColorWhite;
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 21: { // and filled
            uint32_t st_code = 0U;
            if (fake && (mc_dbg_302_ui_fake_status != 0U)) {
                st_code = mc_dbg_302_ui_fake_status;
            } else {
                if (mc_is_killed()) {
                    st_code = 3U; // KILLED
                } else if (mc_sdprint_state() == SdPrintState::Printing) {
                    st_code = 4U; // PRINTING
                } else if (mc_sdprint_state() == SdPrintState::Paused) {
                    st_code = 5U; // PAUSED
                } else if (mc_motion_busy()) {
                    st_code = 2U; // BUSY
                } else {
                    st_code = 1U; // READY
                }
            }

            if (st_code == 3U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "KILLED");
                out_fg = kColorRed;
            } else if (st_code == 2U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "BUSY");
                out_fg = kYellowBusy;
            } else if (st_code == 4U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "PRINTING");
                out_fg = kCyanPrint;
            } else if (st_code == 5U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "PAUSED");
                out_fg = kOrangeTgt;
            } else {
                mc_fmt_text(raw, sizeof(raw), 0U, "IDLE");
                out_fg = kColorGreen;
            }
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 22: { // source entry (USB / USB OTG / SD CARD)
            uint32_t src_code = 1U;
            if (fake && (mc_dbg_311_ui_fake_src != 0U)) {
                src_code = mc_dbg_311_ui_fake_src;
            } else {
                src_code = input_source_real();
            }

            if (src_code == 2U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "USB OTG");
                out_fg = kYellowBusy;
            } else if (src_code == 3U) {
                mc_fmt_text(raw, sizeof(raw), 0U, "SD CARD");
                out_fg = kColorGreen;
            } else {
                src_code = 1U;
                mc_fmt_text(raw, sizeof(raw), 0U, MC_UI_SRC_HOST_TEXT);
                out_fg = kAccFan;
            }
            mc_dbg_312_ui_src_shown = src_code;
            pad_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        case 24: { // in  print (‌)
            uint32_t pct = 0U;
            if (fake) {
                pct = (mc_dbg_359_ui_fake_print_pct > 100U) ? 100U : mc_dbg_359_ui_fake_print_pct;
            } else {
                pct = print_pct_real();
            }
            mc_dbg_545_home_pct_shown = pct;
            const uint16_t pos = mc_fmt_uint(raw, sizeof(raw), 0U, pct);
            if (pos < sizeof(raw) - 1U) {
                raw[pos] = '%';
                raw[pos + 1U] = '\0';
            }
            out_fg = kColorWhite;
            right_and_copy(out_buf, cap, raw, spec.width);
            break;
        }

        default:
            break;
    }
}

//    from   (17 , 0 to 16)
void draw_static_step(uint8_t step) {
    switch (step) {
        case 0:
            mc_display_fill_screen(kScreenBg);
            break;
        case 1:
            mc_gfx_fill_rect(0U, 0U, 480U, 36U, kTopBarBg);
            mc_gfx_fill_rect(0U, 36U, 480U, 2U, kAccentLine);
            break;
        case 2:
            mc_ui_card(432U, 4U, 40U, 28U, 6U, kBtnBg, kBtnBorder);
            mc_icon_menu(440U, 6U, kColorWhite);
            break;
        case 3:
            draw_home_title();
            break;
        case 4: //  andin
            mc_ui_card(8U, 44U, 150U, 80U, 8U, kCardBg, kCardBorder);
            mc_gfx_fill_rect(18U, 45U, 130U, 2U, kAccNozzle);
            mc_icon_nozzle(16U, 52U, kAccNozzle, kIconBody);
            mc_gfx_text(54U, 54U, "NOZZLE", kLabelGray, kCardBg, 1U);
            mc_gfx_text(78U, 90U, "/", kColorWhite, kCardBg, 2U);
            mc_gfx_text(130U, 90U, "C", kColorWhite, kCardBg, 2U);
            mc_gfx_fill_rect(16U, 110U, 134U, 6U, kBarTrack);
            break;
        case 5: //  
            mc_ui_card(165U, 44U, 150U, 80U, 8U, kCardBg, kCardBorder);
            mc_gfx_fill_rect(175U, 45U, 130U, 2U, kAccFan);
            mc_icon_fan(173U, 52U, kAccFan, kFanBody, kFanDisk);
            mc_gfx_text(211U, 54U, "FAN", kLabelGray, kCardBg, 1U);
            mc_gfx_fill_rect(173U, 110U, 134U, 6U, kBarTrack);
            break;
        case 6: //  
            mc_ui_card(322U, 44U, 150U, 80U, 8U, kCardBg, kCardBorder);
            mc_gfx_fill_rect(332U, 45U, 130U, 2U, kAccBed);
            mc_icon_bed(330U, 52U, kAccBed, kIconBody);
            mc_gfx_text(368U, 54U, "BED", kLabelGray, kCardBg, 1U);
            mc_gfx_text(392U, 90U, "/", kColorWhite, kCardBg, 2U);
            mc_gfx_text(444U, 90U, "C", kColorWhite, kCardBg, 2U);
            mc_gfx_fill_rect(330U, 110U, 134U, 6U, kBarTrack);
            break;
        case 7: // and and X
            mc_ui_card(8U, 132U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_gfx_text(16U, 138U, "X", kAxisX, kCardBg, 3U);
            break;
        case 8: // and and Y
            mc_ui_card(126U, 132U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_gfx_text(134U, 138U, "Y", kAxisY, kCardBg, 3U);
            break;
        case 9: // and and Z
            mc_ui_card(244U, 132U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_gfx_text(252U, 138U, "Z", kAxisZ, kCardBg, 3U);
            break;
        case 10: // and and E
            mc_ui_card(362U, 132U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_gfx_text(static_cast<uint16_t>(362U + kExLetterDx), 138U, "EX", kAxisE, kCardBg, 3U);
            break;
        case 11: // and ‌ and machine and source entry
            mc_ui_card(8U, 196U, 464U, 32U, 10U, kCardBg, kCardBorder);
            mc_gfx_text(30U, 204U, "STATUS:", kLabelGray, kCardBg, 2U);
            mc_gfx_text(270U, 204U, "SOURCE:", kLabelGray, kCardBg, 2U);
            break;
        case 12: { // button START
            mc_ui_card(8U, 236U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_icon_play(47U, 242U, kColorGreen);
            const uint16_t tw = mc_gfx_text_width("START", 1U);
            const uint16_t tx = static_cast<uint16_t>(8U + (110U - tw) / 2U);
            mc_gfx_text(tx, 280U, "START", kLabelGray, kCardBg, 1U);
            break;
        }
        case 13: { // button PAUSE
            mc_ui_card(126U, 236U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_icon_pause(165U, 242U, kYellowBusy);
            const uint16_t tw = mc_gfx_text_width("PAUSE", 1U);
            const uint16_t tx = static_cast<uint16_t>(126U + (110U - tw) / 2U);
            mc_gfx_text(tx, 280U, "PAUSE", kLabelGray, kCardBg, 1U);
            break;
        }
        case 14: { // button STOP
            mc_ui_card(244U, 236U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_icon_stop(283U, 242U, kColorRed);
            const uint16_t tw = mc_gfx_text_width("STOP", 1U);
            const uint16_t tx = static_cast<uint16_t>(244U + (110U - tw) / 2U);
            mc_gfx_text(tx, 280U, "STOP", kLabelGray, kCardBg, 1U);
            break;
        }
        case 15: { // button RESET
            mc_ui_card(362U, 236U, 110U, 56U, 8U, kCardBg, kCardBorder);
            mc_icon_reset(401U, 242U, kOrangeTgt);
            const uint16_t tw = mc_gfx_text_width("RESET", 1U);
            const uint16_t tx = static_cast<uint16_t>(362U + (110U - tw) / 2U);
            mc_gfx_text(tx, 280U, "RESET", kLabelGray, kCardBg, 1U);
            break;
        }
        default:
            break;
    }
    mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
}

//  and     in and change
void update_one_field() {
    const uint8_t idx = g_current_field_idx;
    const FieldSpec& spec = kFields[idx];
    FieldCache& cache = g_field_cache[idx];

    if (idx == 0U) { // and SD
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);
        const bool sd_on = fake ? ((mc_dbg_303_ui_fake_media & 0x01U) != 0U) : media_sd_present();
        const bool otg_on = fake ? ((mc_dbg_303_ui_fake_media & 0x02U) != 0U) : media_otg_present();
        mc_dbg_306_ui_media_shown = (sd_on ? 0x01U : 0U) | (otg_on ? 0x02U : 0U);

        const uint8_t state = sd_on ? 1U : 0U;
        const uint16_t color = sd_on ? kColorWhite : kIconOff;
        if (cache.dirty || (cache.state != state)) {
            mc_icon_sd(spec.x, spec.y, color, spec.bg_color);
            cache.state = state;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    } else if (idx == 1U) { // and USB
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);
        const bool sd_on = fake ? ((mc_dbg_303_ui_fake_media & 0x01U) != 0U) : media_sd_present();
        const bool otg_on = fake ? ((mc_dbg_303_ui_fake_media & 0x02U) != 0U) : media_otg_present();
        mc_dbg_306_ui_media_shown = (sd_on ? 0x01U : 0U) | (otg_on ? 0x02U : 0U);

        const uint8_t state = otg_on ? 1U : 0U;
        const uint16_t color = otg_on ? kColorWhite : kIconOff;
        if (cache.dirty || (cache.state != state)) {
            mc_icon_usb(spec.x, spec.y, color, spec.bg_color);
            cache.state = state;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    } else if (idx == 5U) { // and  andin
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);
        int32_t cur_x10 = 0;
        int32_t tgt_x10 = 0;
        bool sensor_ok = false;
        if (fake) {
            cur_x10 = mc_dbg_298_ui_fake_noz_x10;
            tgt_x10 = mc_dbg_300_ui_fake_noz_tgt_x10;
            sensor_ok = (cur_x10 != -9999);
        } else {
            sensor_ok = mc_temp_get_x10(AdcChannel::TempExtruder, &cur_x10);
            tgt_x10 = mc_heater_ex_target_x10();
        }

        uint16_t fill_px = 0U;
        uint16_t fill_color = kAccNozzle;

        if (sensor_ok && (tgt_x10 > 0) && (cur_x10 > 0)) {
            int32_t px = (cur_x10 * 134) / tgt_x10;
            if (px < 0) { px = 0; }
            if (px > 134) { px = 134; }
            fill_px = static_cast<uint16_t>(px);

            if (cur_x10 < tgt_x10 - MC_UI_TEMP_NEAR_X10) {
                fill_color = kAccNozzle;
            } else if (cur_x10 > tgt_x10 + MC_UI_TEMP_NEAR_X10) {
                fill_color = kCoolBlue;
            } else {
                fill_color = kColorGreen;
            }
        }

        const uint8_t state = static_cast<uint8_t>(fill_px);
        if (cache.dirty || (cache.state != state) || (cache.fg_color != fill_color)) {
            mc_ui_progress(spec.x, spec.y, 134U, 6U, fill_px, fill_color, kBarTrack);
            cache.state = state;
            cache.fg_color = fill_color;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    } else if (idx == 8U) { // and  
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);
        uint32_t pct = 0U;
        if (fake) {
            pct = (mc_dbg_304_ui_fake_fan_pct > 100U) ? 100U : mc_dbg_304_ui_fake_fan_pct;
        } else {
            pct = static_cast<uint32_t>((mc_fan_get() * 100U + 127U) / 255U);
        }

        uint16_t fill_px = static_cast<uint16_t>((pct * 134U) / 100U);
        if (fill_px > 134U) { fill_px = 134U; }

        const uint8_t state = static_cast<uint8_t>(fill_px);
        if (cache.dirty || (cache.state != state)) {
            mc_ui_progress(spec.x, spec.y, 134U, 6U, fill_px, kAccFan, kBarTrack);
            cache.state = state;
            cache.fg_color = kAccFan;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    } else if (idx == 12U) { // and  
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);
        int32_t cur_x10 = 0;
        int32_t tgt_x10 = 0;
        bool sensor_ok = false;
        if (fake) {
            cur_x10 = mc_dbg_299_ui_fake_bed_x10;
            tgt_x10 = mc_dbg_301_ui_fake_bed_tgt_x10;
            sensor_ok = (cur_x10 != -9999);
        } else {
            sensor_ok = mc_temp_get_x10(AdcChannel::TempBed, &cur_x10);
            tgt_x10 = mc_heater_bed_target_x10();
        }

        uint16_t fill_px = 0U;
        uint16_t fill_color = kAccBed;

        if (sensor_ok && (tgt_x10 > 0) && (cur_x10 > 0)) {
            int32_t px = (cur_x10 * 134) / tgt_x10;
            if (px < 0) { px = 0; }
            if (px > 134) { px = 134; }
            fill_px = static_cast<uint16_t>(px);

            if (cur_x10 < tgt_x10 - MC_UI_TEMP_NEAR_X10) {
                fill_color = kAccBed;
            } else if (cur_x10 > tgt_x10 + MC_UI_TEMP_NEAR_X10) {
                fill_color = kCoolBlue;
            } else {
                fill_color = kColorGreen;
            }
        }

        const uint8_t state = static_cast<uint8_t>(fill_px);
        if (cache.dirty || (cache.state != state) || (cache.fg_color != fill_color)) {
            mc_ui_progress(spec.x, spec.y, 134U, 6U, fill_px, fill_color, kBarTrack);
            cache.state = state;
            cache.fg_color = fill_color;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    } else if (idx == 23U) { // and   HOME screen
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);
        uint32_t pct = 0U;
        if (fake) {
            pct = (mc_dbg_359_ui_fake_print_pct > 100U) ? 100U : mc_dbg_359_ui_fake_print_pct;
        } else {
            pct = print_pct_real();
        }

        const uint16_t fill_px = static_cast<uint16_t>(pct * 4U);

        // ⚠️  : in FieldCache  state from and uint8_t  and fill_px to 400 in   ‌and.
        // for and 23 value state   and pct (0 to 100) , neither fill_px.
        const uint8_t state = static_cast<uint8_t>(pct);
        if (cache.dirty || (cache.state != state)) {
            mc_ui_progress(spec.x, spec.y, 400U, 10U, fill_px, kCyanPrint, kBarTrack);
            cache.state = state;
            cache.fg_color = kCyanPrint;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    } else if (idx >= 13U && idx <= 16U) { // and and X, Y, Z, E (, label, ON/OFF, USB / arrow ‌triangle)
        const uint8_t axis_idx = idx - 13U;
        const StepAxis axis = static_cast<StepAxis>(axis_idx);
        const bool fake = (mc_dbg_297_ui_fake_on != 0U);

        const bool enabled  = is_axis_enabled(axis_idx);
        const bool positive = fake ? ((mc_dbg_307_ui_fake_axis_dir & (1U << axis_idx)) != 0U)
                                   : (mc_stepper_get_dir(axis) == 1);

        // to‌and  with 308 and 318
        if (positive) {
            mc_dbg_308_ui_dir_shown |= (1U << axis_idx);
        } else {
            mc_dbg_308_ui_dir_shown &= ~(1U << axis_idx);
        }

        if (enabled) {
            mc_dbg_318_ui_axis_white_shown |= (1U << axis_idx);
        } else {
            mc_dbg_318_ui_axis_white_shown &= ~(1U << axis_idx);
        }

        const uint8_t flip = (static_cast<uint8_t>(MC_UI_HOME_ARROW_FLIP_MASK) >> axis_idx) & 1U;
        const bool vis_positive = (positive != (flip != 0U));
        const bool moving       = g_axis_moving[axis_idx];

        uint8_t mode = 0U;
        if (!enabled) {
            mode = 0U;
        } else if (!moving) {
            mode = 3U; // to:  and and
        } else {
            mode = vis_positive ? 1U : 2U; // move:  USB / arrow  move
        }

        const uint8_t state = (enabled ? 1U : 0U) | (positive ? 2U : 0U) | (moving ? 4U : 0U);
        if (cache.dirty || (cache.state != state)) {
            const uint16_t cell_x0 = static_cast<uint16_t>(8U + axis_idx * 118U);
            const uint16_t card_bg  = enabled ? kColorWhite : kCardBg;
            const uint16_t card_brd = enabled ? kActiveBorder : kCardBorder;

            static const uint16_t kInactLetters[4] = { kAxisX, kAxisY, kAxisZ, kAxisE };
            static const uint16_t kActLetters[4]   = { kAxisXDark, kAxisYDark, kAxisZDark, kAxisEDark };
            static const char* const kLetterStr[4] = { "X", "Y", "Z", "EX" };

            const uint16_t letter_fg = enabled ? kActLetters[axis_idx] : kInactLetters[axis_idx];
            const char* const st_str  = enabled ? "ON" : "OFF";
            const uint16_t st_fg      = enabled ? kActiveStatus : kLabelGray;

            const uint16_t letter_dx = (axis_idx == 3U) ? kExLetterDx : 8U;
            const uint16_t status_dx = (axis_idx == 3U) ? kExStatusDx : 40U;

            // 1.   , Axis letter and and ON/OFF
            mc_ui_card(cell_x0, 132U, 110U, 56U, 8U, card_bg, card_brd);
            mc_gfx_text(static_cast<uint16_t>(cell_x0 + letter_dx), 138U, kLetterStr[axis_idx], letter_fg, card_bg, 3U);
            mc_gfx_text(static_cast<uint16_t>(cell_x0 + status_dx), 140U, st_str, st_fg, card_bg, 2U);

            // 2. ‌ to USB / arrow and  USB / arrow‌ horizontal/vertical
            const uint16_t dim_col = enabled ? kDirDimActive : kDirDimInact;
            if (axis_idx == 0U) { // X: USB / arrow horizontal
                mc_gfx_fill_rect(static_cast<uint16_t>(cell_x0 + 80U), 141U, 26U, 18U, card_bg);
                mc_icon_dir_pair_h(static_cast<uint16_t>(cell_x0 + 82U), 143U, mode, kDirPosActive, kDirNegActive, dim_col);
            } else { // Y, Z, E: USB / arrow vertical
                mc_gfx_fill_rect(static_cast<uint16_t>(cell_x0 + 82U), 137U, 18U, 26U, card_bg);
                mc_icon_dir_pair_v(static_cast<uint16_t>(cell_x0 + 84U), 139U, mode, kDirPosActive, kDirNegActive, dim_col);
            }

            cache.state = state;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;

            // 3. dirty   and  and to with ‌neither new drawn and
            g_field_cache[17U + axis_idx].dirty = true;
        }
    } else { //   text
        char new_text[16];
        uint16_t new_fg = kColorWhite;
        format_field(idx, new_text, sizeof(new_text), new_fg);

        uint16_t bg_col = spec.bg_color;
        if (idx >= 17U && idx <= 20U) {
            const uint8_t axis_idx = idx - 17U;
            if (is_axis_enabled(axis_idx)) {
                bg_col = kColorWhite;
            }
        }

        if (cache.dirty || (cache.fg_color != new_fg) || (strcmp(cache.text, new_text) != 0)) {
            mc_gfx_text(spec.x, spec.y, new_text, new_fg, bg_col, spec.scale);
            for (uint16_t i = 0U; i < sizeof(cache.text); ++i) {
                cache.text[i] = new_text[i];
                if (new_text[i] == '\0') { break; }
            }
            cache.fg_color = new_fg;
            cache.dirty = false;
            mc_dbg_295_ui_draw_cnt = mc_dbg_295_ui_draw_cnt + 1U;
        }
    }

    g_current_field_idx = static_cast<uint8_t>((g_current_field_idx + 1U) % kFieldCount);
}

}  // namespace

void mc_ui_init() {
    mc_dbg_293_ui_request = 0U;
    mc_dbg_294_ui_state = 1U;   // 1 =  result splash
    mc_dbg_295_ui_draw_cnt = 0U;
    mc_dbg_296_ui_max_tick_us = 0U;
    mc_dbg_297_ui_fake_on = 0U;
    mc_dbg_298_ui_fake_noz_x10 = 0;
    mc_dbg_299_ui_fake_bed_x10 = 0;
    mc_dbg_300_ui_fake_noz_tgt_x10 = 0;
    mc_dbg_301_ui_fake_bed_tgt_x10 = 0;
    mc_dbg_302_ui_fake_status = 0U;
    mc_dbg_303_ui_fake_media = 0U;
    mc_dbg_304_ui_fake_fan_pct = 0U;
    mc_dbg_305_ui_fake_axis_en = 0U;
    mc_dbg_306_ui_media_shown = 0U;
    mc_dbg_307_ui_fake_axis_dir = 0U;
    mc_dbg_308_ui_dir_shown = 0U;
    mc_dbg_311_ui_fake_src = 0U;
    mc_dbg_312_ui_src_shown = 0U;
    mc_dbg_318_ui_axis_white_shown = 0U;
    mc_dbg_319_ui_sel_shown = 0U;
    mc_dbg_320_ui_enter_cnt = 0U;
    mc_dbg_321_ui_enter_idx = 255U;
    mc_dbg_322_ui_sel_force = 0U;
    mc_dbg_323_ui_page = 0U;
    mc_dbg_324_menu_sel_shown = 0U;
    mc_dbg_325_menu_first_shown = 0U;
    mc_dbg_326_menu_enter_cnt = 0U;
    mc_dbg_327_menu_enter_idx = 255U;
    mc_dbg_328_menu_force = 0U;
    mc_dbg_329_move_sel_shown = 12U;
    mc_dbg_330_move_enter_cnt = 0U;
    mc_dbg_331_move_enter_idx = 255U;
    mc_dbg_332_move_force = 0U;
    mc_dbg_333_move_step_shown = 1U;
    mc_dbg_340_bed_sel_shown = 3U;
    mc_dbg_341_bed_enter_cnt = 0U;
    mc_dbg_342_bed_enter_idx = 255U;
    mc_dbg_343_bed_force = 0U;
    mc_dbg_344_sen_sel_shown = 4U;
    mc_dbg_345_sen_enter_cnt = 0U;
    mc_dbg_346_sen_enter_idx = 255U;
    mc_dbg_347_sen_force = 0U;
    mc_dbg_348_sen_fake = 0U;
    mc_dbg_349_sd_sel_shown = 2U;
    mc_dbg_350_sd_enter_cnt = 0U;
    mc_dbg_351_sd_enter_idx = 255U;
    mc_dbg_352_sd_force = 0U;
    mc_dbg_353_sd_fake = 0U;
    mc_dbg_354_otg_sel_shown = 2U;
    mc_dbg_355_otg_enter_cnt = 0U;
    mc_dbg_356_otg_enter_idx = 255U;
    mc_dbg_357_otg_force = 0U;
    mc_dbg_358_otg_fake = 0U;
    mc_dbg_359_ui_fake_print_pct = 0U;
    mc_dbg_360_about_sel_shown = 0U;
    mc_dbg_361_about_force = 0U;
    mc_dbg_409_home_act_en = 1U;
    mc_dbg_410_home_act_cnt = 0U;
    mc_dbg_411_home_act_last = 255U;
    mc_dbg_412_home_act_refused = 0U;
    mc_dbg_413_home_refuse_reason = 0U;
    mc_dbg_414_home_reset_dry = 0U;
    mc_dbg_415_home_moving_mask = 0U;
    mc_dbg_416_home_fake_move = 0U;

    for (uint8_t i = 0U; i < kFieldCount; ++i) {
        g_field_cache[i].text[0] = '\0';
        g_field_cache[i].fg_color = 0xFFFFU;
        g_field_cache[i].state = 0xFFU;
        g_field_cache[i].dirty = true;
    }

    g_splash_hold_start_ms = 0U;
    g_static_frame_step = 0U;
    g_current_field_idx = 0U;
    mc_ui_msg_init();
    mc_ui_screen_init();
}

void mc_ui_notify_splash(uint32_t result) {
    if ((result == 2U) || (result == 4U)) {
        mc_dbg_294_ui_state = 5U;   // 5 = disabled (display andand/error)
        mc_log(LogLevel::Warn, "ui disabled: display unavailable");
        mc_buzzer_play(Sound::Error);
    } else {
        g_splash_hold_start_ms = mc_millis();
        mc_dbg_294_ui_state = 2U;   // 2 = dwell  from splash
    }
}

void mc_ui_poll() {
    const uint32_t start_us = mc_micros();

    //  with   with  and from deleted and 
    (void)mc_dbg_297_ui_fake_on;
    (void)mc_dbg_298_ui_fake_noz_x10;
    (void)mc_dbg_299_ui_fake_bed_x10;
    (void)mc_dbg_300_ui_fake_noz_tgt_x10;
    (void)mc_dbg_301_ui_fake_bed_tgt_x10;
    (void)mc_dbg_302_ui_fake_status;
    (void)mc_dbg_303_ui_fake_media;
    (void)mc_dbg_304_ui_fake_fan_pct;
    (void)mc_dbg_409_home_act_en;
    (void)mc_dbg_410_home_act_cnt;
    (void)mc_dbg_411_home_act_last;
    (void)mc_dbg_412_home_act_refused;
    (void)mc_dbg_413_home_refuse_reason;
    (void)mc_dbg_414_home_reset_dry;
    (void)mc_dbg_415_home_moving_mask;
    (void)mc_dbg_416_home_fake_move;
    (void)mc_dbg_305_ui_fake_axis_en;
    (void)mc_dbg_306_ui_media_shown;
    (void)mc_dbg_307_ui_fake_axis_dir;
    (void)mc_dbg_308_ui_dir_shown;
    (void)mc_dbg_311_ui_fake_src;
    (void)mc_dbg_312_ui_src_shown;
    (void)mc_dbg_318_ui_axis_white_shown;
    (void)mc_dbg_319_ui_sel_shown;
    (void)mc_dbg_320_ui_enter_cnt;
    (void)mc_dbg_321_ui_enter_idx;
    (void)mc_dbg_322_ui_sel_force;
    (void)mc_dbg_323_ui_page;
    (void)mc_dbg_324_menu_sel_shown;
    (void)mc_dbg_325_menu_first_shown;
    (void)mc_dbg_326_menu_enter_cnt;
    (void)mc_dbg_327_menu_enter_idx;
    (void)mc_dbg_328_menu_force;
    (void)mc_dbg_329_move_sel_shown;
    (void)mc_dbg_330_move_enter_cnt;
    (void)mc_dbg_331_move_enter_idx;
    (void)mc_dbg_332_move_force;
    (void)mc_dbg_333_move_step_shown;
    (void)mc_dbg_334_ex_sel_shown;
    (void)mc_dbg_335_ex_enter_cnt;
    (void)mc_dbg_336_ex_enter_idx;
    (void)mc_dbg_337_ex_force;
    (void)mc_dbg_338_ex_feed_shown;
    (void)mc_dbg_339_ex_fake_rule;
    (void)mc_dbg_340_bed_sel_shown;
    (void)mc_dbg_341_bed_enter_cnt;
    (void)mc_dbg_342_bed_enter_idx;
    (void)mc_dbg_343_bed_force;
    (void)mc_dbg_344_sen_sel_shown;
    (void)mc_dbg_345_sen_enter_cnt;
    (void)mc_dbg_346_sen_enter_idx;
    (void)mc_dbg_347_sen_force;
    (void)mc_dbg_348_sen_fake;
    (void)mc_dbg_349_sd_sel_shown;
    (void)mc_dbg_350_sd_enter_cnt;
    (void)mc_dbg_351_sd_enter_idx;
    (void)mc_dbg_352_sd_force;
    (void)mc_dbg_353_sd_fake;
    (void)mc_dbg_354_otg_sel_shown;
    (void)mc_dbg_355_otg_enter_cnt;
    (void)mc_dbg_356_otg_enter_idx;
    (void)mc_dbg_357_otg_force;
    (void)mc_dbg_358_otg_fake;
    (void)mc_dbg_359_ui_fake_print_pct;
    (void)mc_dbg_360_about_sel_shown;
    (void)mc_dbg_361_about_force;
    (void)mc_dbg_362_touch_cal_force;
    (void)mc_dbg_370_touch_cal_src;
    (void)mc_dbg_371_touch_save_result;
    (void)mc_dbg_544_home_title_mode;
    (void)mc_dbg_545_home_pct_shown;
    (void)mc_dbg_548_pctl_last_act;
    (void)mc_dbg_549_pctl_last_from;
    (void)mc_dbg_550_pctl_refuse;
    (void)mc_dbg_551_key_start_cnt;
    (void)mc_dbg_552_key_stop_cnt;
    (void)mc_dbg_553_key_start_lvl;
    (void)mc_dbg_554_key_stop_lvl;
    (void)mc_dbg_555_ui_jog_block_cnt;

    // step 8.19 and 8.20: and and display ( in HOME screen and  ) and and and
    // from and and subscreens 1 to 8 and 10 step idle (screen TOUCH CAL ).
    const bool scr_can_sleep = (mc_dbg_294_ui_state == 4U) && (mc_dbg_323_ui_page == 0U);
    const bool scr_can_exit  = (mc_dbg_294_ui_state == 4U) && (mc_dbg_323_ui_page != 0U) &&
                               ((mc_dbg_323_ui_page <= 8U) || (mc_dbg_323_ui_page == 10U));
    if (mc_ui_screen_poll(scr_can_sleep, scr_can_exit)) {
        // step 8.20: idle and in and or subscreen; return to HOME screen
        mc_dbg_323_ui_page = 0U;
        (void)mc_encoder_take_clicks();
        (void)mc_encoder_take_press();
        mc_ui_touch_reset();
        if (mc_dbg_294_ui_state != 5U) {
            g_static_frame_step = 0U;
            mc_dbg_294_ui_state = 3U;     // from  HOME screen
            mc_dbg_319_ui_sel_shown = 4U; //  on neither and (index 4)
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    // monitoring   command from    display message in and with HOME screen
    static uint32_t s_last_refuse_seq = 0U;
    const uint32_t cur_refuse_seq = mc_pctl_refuse_seq();
    if (cur_refuse_seq != s_last_refuse_seq) {
        s_last_refuse_seq = cur_refuse_seq;
        if ((mc_pctl_last_refuse_from() == PctlFrom::Key) && (mc_dbg_323_ui_page == 0U)) { // step 12.10: origin and  , neither   and
            const PctlResult res = mc_pctl_last_refuse();
            const uint32_t reason = pctl_res_to_home_reason(res, 0U);
            if (reason != 0U) {
                home_note_refuse(reason);
            }
        }
    }

    // monitoring change and and with ( file /  machine)
    static SdPrintState s_last_title_state = SdPrintState::Idle;
    static char s_last_title_fname[32] = {0};
    const SdPrintState cur_title_state = mc_sdprint_state();
    const char* cur_fname = mc_sdprint_name();

    bool title_changed = (cur_title_state != s_last_title_state);
    if (!title_changed && ((cur_title_state == SdPrintState::Selected) || (cur_title_state == SdPrintState::Printing) || (cur_title_state == SdPrintState::Paused))) {
        for (uint16_t k = 0U; k < 31U; ++k) {
            if (cur_fname[k] != s_last_title_fname[k]) {
                title_changed = true;
                break;
            }
            if (cur_fname[k] == '\0') { break; }
        }
    }

    if (title_changed) {
        s_last_title_state = cur_title_state;
        uint16_t k = 0U;
        while ((cur_fname[k] != '\0') && (k < 31U)) {
            s_last_title_fname[k] = cur_fname[k];
            k++;
        }
        s_last_title_fname[k] = '\0';
        if (!g_home_msg_shown && (mc_dbg_323_ui_page == 0U)) {
            draw_home_title();
        }
    }

    //  change with and and with  with 362 (step 8.15)
    if (mc_dbg_362_touch_cal_force != 0U) {
        const uint32_t f_cal = mc_dbg_362_touch_cal_force;
        mc_dbg_362_touch_cal_force = 0U;
        if (f_cal == 1U) {
            if (mc_dbg_294_ui_state != 5U) {
                mc_dbg_323_ui_page = 9U;
                mc_ui_tcal_open();
            }
        } else if (f_cal == 2U) {
            if (mc_dbg_323_ui_page == 9U) {
                mc_dbg_323_ui_page = 0U;
                mc_dbg_293_ui_request = 1U;
            }
        } else if (f_cal == 3U) {
            (void)mc_tcal_store_clear_start();
        }
    }

    // load and and  step and  from or and settings
    static bool g_boot_touch_loaded = false;
    static bool g_boot_touch_started = false;
    if ((!g_boot_touch_loaded) && (!mc_cfg_boot_busy()) && (mc_dbg_294_ui_state == 4U)) {
        if (!g_boot_touch_started) {
            if (mc_tcal_store_load_start()) {
                g_boot_touch_started = true;
            }
        } else {
            mc_tcal_store_poll();
            const uint8_t st = mc_tcal_store_state();
            if (st != 1U) {   //  load  
                g_boot_touch_loaded = true;
                const uint8_t res = mc_tcal_store_result();
                if (res == 1U) {
                    mc_dbg_370_touch_cal_src = 1U;   // from EEPROM load 
                    if (g_enc_pressed_at_boot) {
                        mc_dbg_323_ui_page = 9U;
                        mc_ui_tcal_open();
                    }
                } else {
                    mc_dbg_370_touch_cal_src = 0U;   //  is not
                    mc_dbg_323_ui_page = 9U;
                    mc_ui_tcal_open();
                }
            }
        }
    }

    // step 8.21: load settings display step and,  from or and settings
    static bool g_boot_disp_loaded  = false;
    static bool g_boot_disp_started = false;
    if ((!g_boot_disp_loaded) && (!mc_cfg_boot_busy()) && (mc_dbg_294_ui_state == 4U)) {
        if (!g_boot_disp_started) {
            if (mc_dispset_load_start()) {
                g_boot_disp_started = true;
            }
        } else {
            mc_dispset_poll();
            const uint8_t st = mc_dispset_state();
            if (st != 1U) {   //  load  
                g_boot_disp_loaded = true;
                const uint8_t res = mc_dispset_result();
                if (res == 1U) {
                    mc_dbg_432_disp_boot_src = 1U;   // from EEPROM load 
                } else if (res == 3U) {
                    mc_dbg_432_disp_boot_src = 0U;   // and  and; default 
                } else {
                    mc_dbg_432_disp_boot_src = 2U;   // error and EEPROM
                }
            }
        }
    }

    // step 8.21: to‌from  display and  save‌  settings display
    mc_ui_display_bg_poll();

    // step 9.1:  screen FILAMENT CHANGE (screen 11)
    if (mc_filchg_active()) {
        if ((mc_dbg_323_ui_page != 11U) && (mc_dbg_323_ui_page != 9U)) {
            mc_ui_msg_abort();   // step 10.1: and MESSAGE screen in and   and filament
            mc_ui_screen_wake();
            mc_dbg_323_ui_page = 11U;
            mc_ui_filchg_open();
        }
    } else {
        if (mc_dbg_323_ui_page == 11U) {
            mc_dbg_323_ui_page = 0U;
            if (mc_dbg_294_ui_state != 5U) {
                g_static_frame_step = 0U;
                mc_dbg_294_ui_state = 3U;   // from  HOME screen
            }
        }
    }

    // step 13.4:  screen HEATING ERROR (screen 13)
    if (mc_hrec_state() == HrecState::WaitUser) {
        if ((mc_dbg_323_ui_page != 13U) && (mc_dbg_323_ui_page != 9U)) {
            mc_ui_msg_abort();   // and MESSAGE screen in and   error heating
            mc_ui_screen_wake();
            mc_dbg_323_ui_page = 13U;
            mc_ui_hrec_open();
        }
    } else {
        if (mc_dbg_323_ui_page == 13U) {
            mc_dbg_323_ui_page = 0U;
            if (mc_dbg_294_ui_state != 5U) {
                g_static_frame_step = 0U;
                mc_dbg_294_ui_state = 3U;   // from  HOME screen
            }
        }
    }

    // step 10.1:  screen MESSAGE (screen 12)
    mc_ui_msg_test_poll();
    if (mc_ui_msg_pending() && (mc_dbg_323_ui_page == 0U) && (mc_dbg_294_ui_state == 4U)) {
        mc_ui_screen_wake();
        mc_dbg_323_ui_page = 12U;
        mc_ui_msg_open();
    }

    //  inand  
    if (mc_dbg_293_ui_request != 0U) {
        mc_dbg_293_ui_request = 0U;
        mc_dbg_323_ui_page = 0U;   // from to HOME screen
        if (mc_dbg_294_ui_state != 5U) {
            g_static_frame_step = 0U;
            mc_dbg_294_ui_state = 3U;   //  directly  
        }
    }


    //  screen  and with (1)
    if (mc_dbg_323_ui_page == 1U) {
        const MenuResult m_res = mc_ui_menu_poll();
        if (m_res == MenuResult::Back) {
            mc_dbg_323_ui_page = 0U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
            if (mc_dbg_294_ui_state != 5U) {
                g_static_frame_step = 0U;
                mc_dbg_294_ui_state = 3U;     // from  HOME screen
                mc_dbg_319_ui_sel_shown = 4U; //  on neither and (index 4)
            }
        } else if (m_res == MenuResult::OpenMove) {
            mc_dbg_323_ui_page = 2U;
            mc_ui_move_open();
        } else if (m_res == MenuResult::OpenExtruder) {
            mc_dbg_323_ui_page = 3U;
            mc_ui_extruder_open();
        } else if (m_res == MenuResult::OpenBed) {
            mc_dbg_323_ui_page = 4U;
            mc_ui_bed_open();
        } else if (m_res == MenuResult::OpenSensors) {
            mc_dbg_323_ui_page = 5U;
            mc_ui_sensors_open();
        } else if (m_res == MenuResult::OpenSd) {
            mc_dbg_323_ui_page = 6U;
            mc_ui_sd_open();
        } else if (m_res == MenuResult::OpenOtg) {
            mc_dbg_323_ui_page = 7U;
            mc_ui_otg_open();
        } else if (m_res == MenuResult::OpenAbout) {
            mc_dbg_323_ui_page = 8U;
            mc_ui_about_open();
        } else if (m_res == MenuResult::OpenDisplay) {
            mc_dbg_323_ui_page = 10U;
            mc_ui_display_open();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  MOVE screen with (2)
    if (mc_dbg_323_ui_page == 2U) {
        const MoveResult mv_res = mc_ui_move_poll();
        if (mv_res == MoveResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(0U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  EXTRUDER screen with (3)
    if (mc_dbg_323_ui_page == 3U) {
        const ExtruderResult ex_res = mc_ui_extruder_poll();
        if (ex_res == ExtruderResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(1U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  HOT BED screen with (4)
    if (mc_dbg_323_ui_page == 4U) {
        const BedResult b_res = mc_ui_bed_poll();
        if (b_res == BedResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(2U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  SENSORS screen with (5)
    if (mc_dbg_323_ui_page == 5U) {
        const SensorsResult s_res = mc_ui_sensors_poll();
        if (s_res == SensorsResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(3U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen SD CARD with (6)
    if (mc_dbg_323_ui_page == 6U) {
        const SdResult sd_res = mc_ui_sd_poll();
        if (sd_res == SdResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(4U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        } else if (sd_res == SdResult::Picked) {
            mc_dbg_323_ui_page = 0U;
            g_static_frame_step = 0U;
            mc_dbg_294_ui_state = 3U;   // from  HOME screen
            mc_ui_touch_reset();
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen USB OTG with (7)
    if (mc_dbg_323_ui_page == 7U) {
        const OtgResult otg_res = mc_ui_otg_poll();
        if (otg_res == OtgResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(5U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        } else if (otg_res == OtgResult::Picked) {
            mc_dbg_323_ui_page = 0U;
            g_static_frame_step = 0U;
            mc_dbg_294_ui_state = 3U;   // from  HOME screen
            mc_ui_touch_reset();
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen ABOUT with (8)
    if (mc_dbg_323_ui_page == 8U) {
        const AboutResult ab_res = mc_ui_about_poll();
        if (ab_res == AboutResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(7U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen TOUCH CAL with (9) (step 8.15)
    if (mc_dbg_323_ui_page == 9U) {
        const TcalResult tc_res = mc_ui_tcal_poll();
        if (tc_res != TcalResult::Stay) {
            mc_dbg_323_ui_page = 0U;
            mc_dbg_293_ui_request = 1U;
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }


    //  screen  screen DISPLAY with (10) (step 8.21)
    if (mc_dbg_323_ui_page == 10U) {
        const DisplayResult dp_res = mc_ui_display_poll();
        if (dp_res == DisplayResult::Back) {
            mc_dbg_323_ui_page = 1U;
            mc_ui_menu_open_at(6U);
            (void)mc_encoder_take_clicks();
            (void)mc_encoder_take_press();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen FILAMENT CHANGE with (11) (step 9.1)
    if (mc_dbg_323_ui_page == 11U) {
        const FilChgUiResult fc_res = mc_ui_filchg_poll();
        (void)fc_res;
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen HEATING ERROR with (13) (step 13.4)
    if (mc_dbg_323_ui_page == 13U) {
        const HrecUiResult hrec_res = mc_ui_hrec_poll();
        (void)hrec_res;
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  screen MESSAGE with (12) (step 10.1)
    if (mc_dbg_323_ui_page == 12U) {
        const MsgUiResult msg_res = mc_ui_msg_poll();
        if (msg_res == MsgUiResult::Closed) {
            mc_dbg_323_ui_page = 0U;
            if (mc_dbg_294_ui_state != 5U) {
                g_static_frame_step = 0U;
                mc_dbg_294_ui_state = 3U;   // from  HOME screen
            }
            mc_ui_touch_reset();
        }
        const uint32_t elapsed_us = mc_micros() - start_us;
        if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
            mc_dbg_296_ui_max_tick_us = elapsed_us;
        }
        return;
    }

    //  screen  0 or 1 with,  mc_dbg_332_move_force  entry directly to MOVE screen
    if (mc_dbg_332_move_force != 0U) {
        const uint32_t f_move = mc_dbg_332_move_force;
        if ((f_move == 1U) || ((f_move >= 3U) && (f_move <= 15U))) {
            if (f_move == 1U) {
                mc_dbg_332_move_force = 0U;
            }
            mc_ui_move_open();
            mc_dbg_323_ui_page = 2U;
            (void)mc_ui_move_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_move == 2U) {
            mc_dbg_332_move_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_337_ex_force  entry directly to EXTRUDER screen
    if (mc_dbg_337_ex_force != 0U) {
        const uint32_t f_ex = mc_dbg_337_ex_force;
        if ((f_ex == 1U) || ((f_ex >= 3U) && (f_ex <= 10U))) {
            if (f_ex == 1U) {
                mc_dbg_337_ex_force = 0U;
            }
            mc_ui_extruder_open();
            mc_dbg_323_ui_page = 3U;
            (void)mc_ui_extruder_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_ex == 2U) {
            mc_dbg_337_ex_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_343_bed_force  entry directly to HOT BED screen
    if (mc_dbg_343_bed_force != 0U) {
        const uint32_t f_bed = mc_dbg_343_bed_force;
        if ((f_bed == 1U) || ((f_bed >= 3U) && (f_bed <= 6U))) {
            if (f_bed == 1U) {
                mc_dbg_343_bed_force = 0U;
            }
            mc_ui_bed_open();
            mc_dbg_323_ui_page = 4U;
            (void)mc_ui_bed_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_bed == 2U) {
            mc_dbg_343_bed_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_347_sen_force  entry directly to SENSORS screen
    if (mc_dbg_347_sen_force != 0U) {
        const uint32_t f_sen = mc_dbg_347_sen_force;
        if ((f_sen == 1U) || ((f_sen >= 3U) && (f_sen <= 7U))) {
            if (f_sen == 1U) {
                mc_dbg_347_sen_force = 0U;
            }
            mc_ui_sensors_open();
            mc_dbg_323_ui_page = 5U;
            (void)mc_ui_sensors_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_sen == 2U) {
            mc_dbg_347_sen_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_352_sd_force  entry directly to screen SD CARD
    if (mc_dbg_352_sd_force != 0U) {
        const uint32_t f_sd = mc_dbg_352_sd_force;
        if ((f_sd == 1U) || ((f_sd >= 3U) && (f_sd <= 5U))) {
            if (f_sd == 1U) {
                mc_dbg_352_sd_force = 0U;
            }
            mc_ui_sd_open();
            mc_dbg_323_ui_page = 6U;
            (void)mc_ui_sd_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_sd == 2U) {
            mc_dbg_352_sd_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_357_otg_force  entry directly to screen USB OTG
    if (mc_dbg_357_otg_force != 0U) {
        const uint32_t f_otg = mc_dbg_357_otg_force;
        if ((f_otg == 1U) || ((f_otg >= 3U) && (f_otg <= 5U))) {
            if (f_otg == 1U) {
                mc_dbg_357_otg_force = 0U;
            }
            mc_ui_otg_open();
            mc_dbg_323_ui_page = 7U;
            (void)mc_ui_otg_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_otg == 2U) {
            mc_dbg_357_otg_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_361_about_force  entry directly to screen ABOUT
    if (mc_dbg_361_about_force != 0U) {
        const uint32_t f_about = mc_dbg_361_about_force;
        if (f_about == 1U) {
            mc_dbg_361_about_force = 0U;
            mc_ui_about_open();
            mc_dbg_323_ui_page = 8U;
            (void)mc_ui_about_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_about == 2U) {
            mc_dbg_361_about_force = 0U;
        }
    }

    //  screen  0 or 1 with,  mc_dbg_424_disp_force  entry directly to screen DISPLAY
    if (mc_dbg_424_disp_force != 0U) {
        const uint32_t f_disp = mc_dbg_424_disp_force;
        if (f_disp == 1U) {
            mc_dbg_424_disp_force = 0U;
            mc_ui_display_open();
            mc_dbg_323_ui_page = 10U;
            (void)mc_ui_display_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_disp == 2U) {
            mc_dbg_424_disp_force = 0U;
        }
    }

    //  screen  HOME screen with (0),  mc_dbg_328_menu_force  enter menu
    if (mc_dbg_328_menu_force != 0U) {
        const uint32_t f_val = mc_dbg_328_menu_force;
        if ((f_val == 1U) || ((f_val >= 3U) && (f_val <= 11U))) {
            mc_ui_menu_open();
            mc_dbg_323_ui_page = 1U;
            (void)mc_ui_menu_poll();
            const uint32_t elapsed_us = mc_micros() - start_us;
            if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
                mc_dbg_296_ui_max_tick_us = elapsed_us;
            }
            return;
        } else if (f_val == 2U) {
            mc_dbg_328_menu_force = 0U;
        }
    }

    switch (mc_dbg_294_ui_state) {
        case 2: { // dwell  from splash
            if (mc_time_elapsed_ms(g_splash_hold_start_ms, MC_UI_SPLASH_HOLD_MS)) {
                g_static_frame_step = 0U;
                mc_dbg_294_ui_state = 3U;   //  to   
            }
            break;
        }

        case 3: { //   to   
            if (g_static_frame_step < 16U) {
                draw_static_step(g_static_frame_step);
                g_static_frame_step++;
                if (g_static_frame_step >= 16U) {
                    for (uint8_t i = 0U; i < kFieldCount; ++i) {
                        g_field_cache[i].dirty = true;
                        g_field_cache[i].text[0] = '\0';
                        g_field_cache[i].fg_color = 0xFFFFU;
                        g_field_cache[i].state = 0xFFU;
                    }
                    g_current_field_idx = 0U;
                    mc_dbg_294_ui_state = 4U;   //  

                    // step 8.2: step enter  /from , ‌ and   and  ‌and and  neither  drawn ‌and
                    (void)mc_encoder_take_clicks();
                    (void)mc_encoder_take_press();
                    mc_ui_touch_reset();
                    if (mc_dbg_319_ui_sel_shown >= 5U) {
                        mc_dbg_319_ui_sel_shown = 0U;
                    }
                    draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown), kColorWhite);
                }
            }
            break;
        }

        case 4: { //   (filledfrom andin + to‌and   in  and)
            // 1.  select with with  with mc_dbg_322_ui_sel_force (1 to 5)
            if ((mc_dbg_322_ui_sel_force >= 1U) && (mc_dbg_322_ui_sel_force <= 5U)) {
                const uint32_t target_idx = mc_dbg_322_ui_sel_force - 1U;
                mc_dbg_322_ui_sel_force = 0U;
                if (target_idx != mc_dbg_319_ui_sel_shown) {
                    draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown),
                                          kOptionRects[mc_dbg_319_ui_sel_shown].bg_color);
                    mc_dbg_319_ui_sel_shown = target_idx;
                    draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown), kColorWhite);
                }
            }

            // 2. and ‌  andin and change neither‌ highlighted
            const int32_t clicks = mc_encoder_take_clicks();
            if (clicks != 0) {
                int32_t new_idx = static_cast<int32_t>(mc_dbg_319_ui_sel_shown) + clicks;
                while (new_idx < 0) {
                    new_idx += 5;
                }
                while (new_idx >= 5) {
                    new_idx %= 5;
                }
                const uint32_t new_sel = static_cast<uint32_t>(new_idx);
                if (new_sel != mc_dbg_319_ui_sel_shown) {
                    draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown),
                                          kOptionRects[mc_dbg_319_ui_sel_shown].bg_color);
                    mc_dbg_319_ui_sel_shown = new_sel;
                    draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown), kColorWhite);
                }
            }

            // 2.5  (step 8.16): to on buttons    to  neither and  andin 
            bool touch_enter = false;
            {
                const TouchGesture tg = mc_ui_touch_poll();
                if (tg.evt == TouchEvt::Tap) {
                    int32_t hit = -1;
                    // area button MENU for  ‌ from   (and with )
                    if (mc_ui_touch_in_rect(tg.x, tg.y, 416U, 0U, 64U, 40U)) {
                        hit = 4;
                    } else {
                        for (uint8_t i = 0U; i < 4U; ++i) {
                            if (mc_ui_touch_in_rect(tg.x, tg.y, kOptionRects[i].x, kOptionRects[i].y,
                                                    kOptionRects[i].w, kOptionRects[i].h)) {
                                hit = static_cast<int32_t>(i);
                                break;
                            }
                        }
                    }
                    if (hit >= 0) {
                        mc_ui_touch_accept(static_cast<uint32_t>(hit + 1));
                        if (static_cast<uint32_t>(hit) != mc_dbg_319_ui_sel_shown) {
                            draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown),
                                                  kOptionRects[mc_dbg_319_ui_sel_shown].bg_color);
                            mc_dbg_319_ui_sel_shown = static_cast<uint32_t>(hit);
                            draw_option_highlight(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown), kColorWhite);
                        }
                        touch_enter = true;
                    }
                }
            }

            // 3. and  button andin ()
            const bool enc_enter = mc_encoder_take_press();
            if (touch_enter || enc_enter) {
                mc_dbg_320_ui_enter_cnt = mc_dbg_320_ui_enter_cnt + 1U;
                mc_dbg_321_ui_enter_idx = mc_dbg_319_ui_sel_shown;
                if (mc_dbg_319_ui_sel_shown == 4U) { //  on neither and
                    mc_ui_menu_open();
                    mc_dbg_323_ui_page = 1U;
                } else {
                    home_run_action(static_cast<uint8_t>(mc_dbg_319_ui_sel_shown));
                }
            }

            home_axis_motion_poll();
            home_msg_poll();

            // 4. to‌and  
            update_one_field();
            break;
        }

        default:
            break;
    }

    const uint32_t elapsed_us = mc_micros() - start_us;
    if (elapsed_us > mc_dbg_296_ui_max_tick_us) {
        mc_dbg_296_ui_max_tick_us = elapsed_us;
    }
}

}  // namespace mc
