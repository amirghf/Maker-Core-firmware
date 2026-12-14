// کنترل چاپ: مدیریت متمرکز فرمان‌های START، PAUSE، STOP (بند ۱۲.۱۰).
// هیچ هدر ST اینجا include نمی‌شود.
#include "print_ctrl.h"
#include "sd_print.h"
#include "error.h"
#include "filament_change.h"
#include "filament_load.h"
#include "heat_recover.h"
#include "print_prep.h"
#include "quick_stop.h"
#include "host_stop.h"
#include "command_queue.h"
#include "../gcode/gcode_dispatch.h"
#include "../hal/hal_buzzer.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_548_pctl_last_act  = 0U; // خواندنی: آخرین کار موفق: 0 هیچ، 1 start، 2 pause، 3 resume، 4 stop
volatile uint32_t mc_dbg_549_pctl_last_from = 0U; // خواندنی: منشأ آخرین کار: 1 صفحه، 2 کلید فیزیکی
volatile uint32_t mc_dbg_550_pctl_refuse    = 0U; // خواندنی: آخرین رد شدن: 0 هیچ، 1 Killed، 2 NoFile، 3 FilChange، 4 WrongState، 5 StartFailed، 6 PrepSensor، 7 NoFilament
volatile uint32_t mc_dbg_562_pctl_refuse_from = 0U; // خواندنی: منشأ آخرین رد شدن: 0 هیچ، 1 صفحه، 2 کلید فیزیکی (بند ۱۲.۱۰)
}

namespace mc {
namespace {

static uint32_t   g_refuse_seq  = 0U;
static PctlResult g_last_refuse = PctlResult::Ok;
static PctlFrom   g_last_refuse_from = PctlFrom::Screen; // منشأ آخرین رد شدن

static PctlResult record_refuse(PctlFrom from, PctlResult res) {
    mc_dbg_550_pctl_refuse = static_cast<uint32_t>(res);
    mc_dbg_562_pctl_refuse_from = static_cast<uint32_t>(from); // منشأ همین رد شدن
    g_last_refuse = res;
    g_last_refuse_from = from;                                  // منشأ همین رد شدن
    g_refuse_seq++;
    if (from == PctlFrom::Key) {
        mc_buzzer_click(MC_UI_REFUSE_BEEP_MS);
    }
    return res;
}

}  // namespace

uint32_t mc_pctl_refuse_seq() {
    return g_refuse_seq;
}

PctlResult mc_pctl_last_refuse() {
    return g_last_refuse;
}

PctlFrom mc_pctl_last_refuse_from() {
    return g_last_refuse_from;
}

PctlResult mc_pctl_start(PctlFrom from) {
    if (mc_is_killed()) {
        return record_refuse(from, PctlResult::Killed);
    }
    if (mc_hrec_state() == HrecState::WaitUser) {
        mc_hrec_continue();
        mc_dbg_548_pctl_last_act  = 3U; // 3 = ادامه چاپ
        mc_dbg_549_pctl_last_from = static_cast<uint32_t>(from);
        mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
        return PctlResult::Ok;
    } else if (mc_hrec_state() != HrecState::Idle) {
        return record_refuse(from, PctlResult::WrongState);
    }

    if (mc_filchg_active() || mc_fload_active()) {
        return record_refuse(from, PctlResult::FilChange);
    }

    const SdPrintState state = mc_sdprint_state();
    if (state == SdPrintState::Selected) {
        const PctlResult prep_res = mc_prep_check();
        if (prep_res != PctlResult::Ok) {
            return record_refuse(from, prep_res);
        }
        mc_hrec_reset_count();
        if (mc_sdprint_start()) {
            mc_prep_apply();
            mc_dbg_548_pctl_last_act  = 1U; // 1 = شروع
            mc_dbg_549_pctl_last_from = static_cast<uint32_t>(from);
            mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
            return PctlResult::Ok;
        } else {
            return record_refuse(from, PctlResult::StartFailed);
        }
    } else if (state == SdPrintState::Paused) {
        if (mc_sdprint_start()) {
            mc_dbg_548_pctl_last_act  = 3U; // 3 = ادامه چاپ
            mc_dbg_549_pctl_last_from = static_cast<uint32_t>(from);
            mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
            return PctlResult::Ok;
        } else {
            return record_refuse(from, PctlResult::StartFailed);
        }
    } else if (state == SdPrintState::Printing) {
        return record_refuse(from, PctlResult::WrongState);
    } else {
        return record_refuse(from, PctlResult::NoFile);
    }
}

PctlResult mc_pctl_pause(PctlFrom from) {
    if (mc_is_killed()) {
        return record_refuse(from, PctlResult::Killed);
    }

    if (mc_sdprint_state() == SdPrintState::Printing) {
        if (mc_sdprint_pause()) {
            mc_dbg_548_pctl_last_act  = 2U; // 2 = توقف موقت (مکث)
            mc_dbg_549_pctl_last_from = static_cast<uint32_t>(from);
            mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
            return PctlResult::Ok;
        }
    }
    return record_refuse(from, PctlResult::WrongState);
}

PctlResult mc_pctl_stop(PctlFrom from) {
    const bool host_active = mc_host_stop_is_active() || mc_hrec_host_waiting();
    uint32_t pending_ok = 0U;
    if (host_active) {
        pending_ok = mc_cmdq_count();
        if (mc_dispatch_active_is_host()) { pending_ok++; }
    }
    mc_quick_stop();
    if (host_active && !mc_is_killed()) {
        mc_host_stop_latch(pending_ok);
    }
    mc_dbg_548_pctl_last_act  = 4U; // 4 = توقف کامل
    mc_dbg_549_pctl_last_from = static_cast<uint32_t>(from);
    mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
    return PctlResult::Ok;
}

}  // namespace mc
