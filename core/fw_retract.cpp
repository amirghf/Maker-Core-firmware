// Firmware Retract and Recover (G10, G11, M207, M208).
#include "fw_retract.h"
#include "machine_state.h"
#include "motion_cmd.h"
#include "motion_modes.h"
#include "log.h"
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_664_fwr_state = 0; // Read-only: 0 = not retracted, 1 = retracted
}

namespace mc {
namespace {

bool  g_retracted      = false;
float g_retract_length = MC_RETRACT_LENGTH_MM;
float g_retract_feed   = MC_RETRACT_FEED_MM_MIN;
float g_recover_extra  = MC_RETRACT_RECOVER_EXTRA_MM;
float g_recover_feed   = MC_RETRACT_RECOVER_FEED_MM_MIN;

struct RetractCmdCtx {
    GcodeCommand synthetic_cmd;
    float        saved_feed;
    bool         in_progress;
};

RetractCmdCtx g_fwr_ctx = {};

void update_debug() {
    mc_dbg_664_fwr_state = g_retracted ? 1U : 0U;
}

}  // namespace

void mc_fw_retract_init() {
    g_retracted      = false;
    g_retract_length = MC_RETRACT_LENGTH_MM;
    g_retract_feed   = MC_RETRACT_FEED_MM_MIN;
    g_recover_extra  = MC_RETRACT_RECOVER_EXTRA_MM;
    g_recover_feed   = MC_RETRACT_RECOVER_FEED_MM_MIN;
    g_fwr_ctx.in_progress = false;
    update_debug();
}

void mc_fw_retract_abort() {
    g_retracted           = false;
    g_fwr_ctx.in_progress = false;
    update_debug();
}

float mc_fw_retract_length_get() { return g_retract_length; }

bool mc_fw_retract_length_set(float mm) {
    if (isnan(mm) || (mm < 0.0f) || (mm > MC_RETRACT_MAX_MM)) { return false; }
    g_retract_length = mm;
    return true;
}

float mc_fw_retract_feed_get() { return g_retract_feed; }

bool mc_fw_retract_feed_set(float mm_min) {
    if (isnan(mm_min) || (mm_min < kModeMinFeedMmMin) || (mm_min > kModeMaxFeedMmMin)) { return false; }
    g_retract_feed = mm_min;
    return true;
}

float mc_fw_retract_recover_extra_get() { return g_recover_extra; }

bool mc_fw_retract_recover_extra_set(float mm) {
    if (isnan(mm) || (fabsf(mm) > MC_RETRACT_MAX_MM)) { return false; }
    g_recover_extra = mm;
    return true;
}

float mc_fw_retract_recover_feed_get() { return g_recover_feed; }

bool mc_fw_retract_recover_feed_set(float mm_min) {
    if (isnan(mm_min) || (mm_min < kModeMinFeedMmMin) || (mm_min > kModeMaxFeedMmMin)) { return false; }
    g_recover_feed = mm_min;
    return true;
}

bool mc_fw_retract_is_retracted() { return g_retracted; }

void mc_fw_retract_set_retracted(bool retracted) {
    g_retracted = retracted;
    update_debug();
}

GcodeStatus mc_fw_retract_exec_g10(bool first_call) {
    if (first_call) {
        if (g_retracted) {
            return GcodeStatus::Done;
        }

        g_fwr_ctx.saved_feed = mc_mode_feed_get_mmin();
        g_fwr_ctx.synthetic_cmd = {};
        g_fwr_ctx.synthetic_cmd.letter = 'G';
        g_fwr_ctx.synthetic_cmd.number = 1;
        g_fwr_ctx.synthetic_cmd.sub    = -1;

        g_fwr_ctx.synthetic_cmd.params[0].letter    = 'E';
        g_fwr_ctx.synthetic_cmd.params[0].has_value = true;
        if (mc_mode_e_relative_get()) {
            g_fwr_ctx.synthetic_cmd.params[0].value = -g_retract_length;
        } else {
            g_fwr_ctx.synthetic_cmd.params[0].value = mc_position_get(3U) - g_retract_length;
        }

        g_fwr_ctx.synthetic_cmd.params[1].letter    = 'F';
        g_fwr_ctx.synthetic_cmd.params[1].has_value = true;
        g_fwr_ctx.synthetic_cmd.params[1].value     = g_retract_feed;

        g_fwr_ctx.synthetic_cmd.param_count = 2;
        g_fwr_ctx.in_progress = true;

        const GcodeStatus st = mc_gmove_run(g_fwr_ctx.synthetic_cmd, true);
        if (st == GcodeStatus::Done) {
            (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
            mc_fw_retract_set_retracted(true);
            g_fwr_ctx.in_progress = false;
            return GcodeStatus::Done;
        } else if (st == GcodeStatus::Busy) {
            return GcodeStatus::Busy;
        } else {
            (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
            g_fwr_ctx.in_progress = false;
            return GcodeStatus::Error;
        }
    }

    if (!g_fwr_ctx.in_progress) {
        return GcodeStatus::Done;
    }

    const GcodeStatus st = mc_gmove_run(g_fwr_ctx.synthetic_cmd, false);
    if (st == GcodeStatus::Done) {
        (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
        mc_fw_retract_set_retracted(true);
        g_fwr_ctx.in_progress = false;
        return GcodeStatus::Done;
    } else if (st == GcodeStatus::Busy) {
        return GcodeStatus::Busy;
    } else {
        (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
        g_fwr_ctx.in_progress = false;
        return GcodeStatus::Error;
    }
}

GcodeStatus mc_fw_retract_exec_g11(bool first_call) {
    if (first_call) {
        if (!g_retracted) {
            return GcodeStatus::Done;
        }

        const float recover_len = g_retract_length + g_recover_extra;

        g_fwr_ctx.saved_feed = mc_mode_feed_get_mmin();
        g_fwr_ctx.synthetic_cmd = {};
        g_fwr_ctx.synthetic_cmd.letter = 'G';
        g_fwr_ctx.synthetic_cmd.number = 1;
        g_fwr_ctx.synthetic_cmd.sub    = -1;

        g_fwr_ctx.synthetic_cmd.params[0].letter    = 'E';
        g_fwr_ctx.synthetic_cmd.params[0].has_value = true;
        if (mc_mode_e_relative_get()) {
            g_fwr_ctx.synthetic_cmd.params[0].value = recover_len;
        } else {
            g_fwr_ctx.synthetic_cmd.params[0].value = mc_position_get(3U) + recover_len;
        }

        g_fwr_ctx.synthetic_cmd.params[1].letter    = 'F';
        g_fwr_ctx.synthetic_cmd.params[1].has_value = true;
        g_fwr_ctx.synthetic_cmd.params[1].value     = g_recover_feed;

        g_fwr_ctx.synthetic_cmd.param_count = 2;
        g_fwr_ctx.in_progress = true;

        const GcodeStatus st = mc_gmove_run(g_fwr_ctx.synthetic_cmd, true);
        if (st == GcodeStatus::Done) {
            (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
            mc_fw_retract_set_retracted(false);
            g_fwr_ctx.in_progress = false;
            return GcodeStatus::Done;
        } else if (st == GcodeStatus::Busy) {
            return GcodeStatus::Busy;
        } else {
            (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
            g_fwr_ctx.in_progress = false;
            return GcodeStatus::Error;
        }
    }

    if (!g_fwr_ctx.in_progress) {
        return GcodeStatus::Done;
    }

    const GcodeStatus st = mc_gmove_run(g_fwr_ctx.synthetic_cmd, false);
    if (st == GcodeStatus::Done) {
        (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
        mc_fw_retract_set_retracted(false);
        g_fwr_ctx.in_progress = false;
        return GcodeStatus::Done;
    } else if (st == GcodeStatus::Busy) {
        return GcodeStatus::Busy;
    } else {
        (void)mc_mode_feed_set(g_fwr_ctx.saved_feed);
        g_fwr_ctx.in_progress = false;
        return GcodeStatus::Error;
    }
}

}  // namespace mc
