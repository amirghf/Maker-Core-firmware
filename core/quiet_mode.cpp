// Quiet mode service: speed/accel scaling, resonance band avoidance, and motor idle management (steps 16.2, 16.3, 16.4).
#include "quiet_mode.h"
#include "motion_limits.h"
#include "eeprom_at24.h"
#include "crc32.h"
#include "settings_store.h"
#include "settings_boot.h"
#include "touch_cal_store.h"
#include "disp_settings.h"
#include "hal_time.h"
#include <string.h>
#include <math.h>

extern "C" {
volatile uint32_t mc_dbg_709_qm_enabled               = 0;
volatile uint32_t mc_dbg_710_qm_feed_pct              = 0;
volatile uint32_t mc_dbg_711_qm_acc_pct               = 0;
volatile int32_t  mc_dbg_712_qm_eff_feed_x_x1000      = 0;
volatile int32_t  mc_dbg_713_qm_eff_acc_print_x1000   = 0;
volatile uint32_t mc_dbg_714_qm_store_state           = 0;
volatile uint32_t mc_dbg_715_qm_store_result          = 0;
volatile uint32_t mc_dbg_716_qm_boot_src              = 0;
volatile uint32_t mc_dbg_717_qm_clear_force           = 0;

volatile uint32_t mc_dbg_718_bd_applied_cnt           = 0;
volatile uint32_t mc_dbg_719_bd_last_axis             = 255;
volatile int32_t  mc_dbg_720_bd_last_from_x1000      = 0;
volatile int32_t  mc_dbg_721_bd_last_to_x1000        = 0;
volatile uint32_t mc_dbg_722_bd_skipped_cnt           = 0;

volatile uint32_t mc_dbg_723_id_off_xye_cnt           = 0;
volatile uint32_t mc_dbg_724_id_off_z_cnt             = 0;
volatile uint32_t mc_dbg_725_id_xye_s                 = 0;
volatile uint32_t mc_dbg_726_id_z_s                   = 0;
volatile uint32_t mc_dbg_727_id_elapsed_s             = 0;
}

namespace mc {
namespace {

enum class Job : uint8_t { None = 0, Load = 1, Save = 2, Clear = 3 };
enum class SubStep : uint8_t { WaitStart = 0, WaitEepromWrite = 1, WaitEepromRead = 2, WaitVerifyStart = 3, WaitVerifyRead = 4 };

constexpr uint16_t kQuietRecLen = 92U;   // Total EEPROM record length (bytes)
constexpr uint16_t kQuietCrcLen = 88U;   // Bytes included in CRC32 calculation

Job      g_job          = Job::None;
uint8_t  g_state        = 0U;   // 0 idle, 1 in progress, 2 done, 3 error
uint8_t  g_result       = 0U;   // 0 none, 1 success, 2 timeout, 3 invalid, 4 verify failed
SubStep  g_substep      = SubStep::WaitStart;
uint32_t g_t_start      = 0U;
bool     g_boot_loaded  = false;

uint8_t  g_rec_buf[kQuietRecLen];
uint8_t  g_wbuf[kQuietRecLen];

// RAM Settings
bool     g_enabled      = (MC_QUIET_DEFAULT_ENABLED != 0);
uint8_t  g_feed_pct     = MC_QUIET_FEED_PCT_DEFAULT;
uint8_t  g_acc_pct      = MC_QUIET_ACC_PCT_DEFAULT;
uint16_t g_idle_xye_s   = MC_QUIET_IDLE_XYE_S_DEFAULT;
uint16_t g_idle_z_s     = MC_QUIET_IDLE_Z_S_DEFAULT;
float    g_bands[3][3][2];   // axis 0..2 (X,Y,Z), band 0..2, [0]=lo, [1]=hi (mm/s)

void pack_uint16(uint8_t* dst, uint16_t val) {
    dst[0] = static_cast<uint8_t>(val & 0xFFU);
    dst[1] = static_cast<uint8_t>((val >> 8) & 0xFFU);
}

uint16_t unpack_uint16(const uint8_t* src) {
    return static_cast<uint16_t>(src[0]) | (static_cast<uint16_t>(src[1]) << 8);
}

void pack_uint32(uint8_t* dst, uint32_t val) {
    dst[0] = static_cast<uint8_t>(val & 0xFFU);
    dst[1] = static_cast<uint8_t>((val >> 8) & 0xFFU);
    dst[2] = static_cast<uint8_t>((val >> 16) & 0xFFU);
    dst[3] = static_cast<uint8_t>((val >> 24) & 0xFFU);
}

uint32_t unpack_uint32(const uint8_t* src) {
    return static_cast<uint32_t>(src[0]) |
          (static_cast<uint32_t>(src[1]) << 8) |
          (static_cast<uint32_t>(src[2]) << 16) |
          (static_cast<uint32_t>(src[3]) << 24);
}

void pack_float(uint8_t* dst, float val) {
    uint32_t u;
    memcpy(&u, &val, sizeof(u));
    pack_uint32(dst, u);
}

float unpack_float(const uint8_t* src) {
    const uint32_t u = unpack_uint32(src);
    float val;
    memcpy(&val, &u, sizeof(val));
    return val;
}

void finish(uint8_t state, uint8_t result) {
    g_state  = state;
    g_result = result;
    g_job    = Job::None;
}

bool start_blocked() {
    return mc_cfg_boot_busy() || (mc_settings_state() == SettingsState::Busy) ||
           (g_state == 1U) || (mc_tcal_store_state() == 1U) || (mc_dispset_state() == 1U);
}

void begin(Job job) {
    g_job     = job;
    g_state   = 1U;
    g_result  = 0U;
    g_substep = SubStep::WaitStart;
    g_t_start = mc_millis();
}

void update_debug_vars() {
    mc_dbg_709_qm_enabled              = g_enabled ? 1U : 0U;
    mc_dbg_710_qm_feed_pct             = g_feed_pct;
    mc_dbg_711_qm_acc_pct              = g_acc_pct;
    mc_dbg_712_qm_eff_feed_x_x1000     = static_cast<int32_t>(mc_quiet_feed_eff(0U) * 1000.0f + 0.5f);
    mc_dbg_713_qm_eff_acc_print_x1000  = static_cast<int32_t>(mc_quiet_acc_eff(0U) * 1000.0f + 0.5f);
    mc_dbg_714_qm_store_state          = g_state;
    mc_dbg_715_qm_store_result         = g_result;
    mc_dbg_725_id_xye_s                = g_idle_xye_s;
    mc_dbg_726_id_z_s                  = g_idle_z_s;
}

}  // namespace

void mc_quiet_init() {
    g_job         = Job::None;
    g_state       = 0U;
    g_result      = 0U;
    g_substep     = SubStep::WaitStart;
    g_boot_loaded = false;

    mc_quiet_defaults();

    mc_dbg_714_qm_store_state          = 0U;
    mc_dbg_715_qm_store_result         = 0U;
    mc_dbg_716_qm_boot_src             = 0U;
    mc_dbg_717_qm_clear_force          = 0U;

    mc_dbg_718_bd_applied_cnt          = 0U;
    mc_dbg_719_bd_last_axis            = 255U;
    mc_dbg_720_bd_last_from_x1000     = 0;
    mc_dbg_721_bd_last_to_x1000       = 0;
    mc_dbg_722_bd_skipped_cnt          = 0U;

    mc_dbg_723_id_off_xye_cnt          = 0U;
    mc_dbg_724_id_off_z_cnt            = 0U;
    mc_dbg_727_id_elapsed_s            = 0U;

    update_debug_vars();
}

void mc_quiet_defaults() {
    g_enabled    = (MC_QUIET_DEFAULT_ENABLED != 0);
    g_feed_pct   = MC_QUIET_FEED_PCT_DEFAULT;
    g_acc_pct    = MC_QUIET_ACC_PCT_DEFAULT;
    g_idle_xye_s = MC_QUIET_IDLE_XYE_S_DEFAULT;
    g_idle_z_s   = MC_QUIET_IDLE_Z_S_DEFAULT;
    memset(g_bands, 0, sizeof(g_bands));
    update_debug_vars();
}

void mc_quiet_poll() {
    // 1) Test handle clear force request
    if (mc_dbg_717_qm_clear_force != 0U) {
        mc_dbg_717_qm_clear_force = 0U;
        (void)mc_quiet_clear_start();
    }

    // 2) Auto boot load
    if (!g_boot_loaded && (g_state == 0U)) {
        if (mc_quiet_load_start()) {
            g_boot_loaded = true;
        }
    }

    // 3) Progress active EEPROM operation
    if (g_state == 1U) {
        if (mc_time_elapsed_ms(g_t_start, MC_QUIET_TIMEOUT_MS)) {
            finish(3U, 2U);   // Timeout
            if (!g_boot_loaded) { g_boot_loaded = true; mc_dbg_716_qm_boot_src = 2U; }
            update_debug_vars();
            return;
        }

        const EepromState ee_st = mc_eeprom_state();

        if (g_job == Job::Load) {
            if (g_substep == SubStep::WaitStart) {
                if ((mc_settings_state() == SettingsState::Busy) || (ee_st == EepromState::Busy)) { return; }
                if (mc_eeprom_read_start(MC_QUIET_ADDR, g_rec_buf, kQuietRecLen)) {
                    g_substep = SubStep::WaitEepromRead;
                }
                return;
            }
            if (g_substep == SubStep::WaitEepromRead) {
                if (ee_st == EepromState::Busy) { return; }
                if (ee_st == EepromState::Error) {
                    finish(3U, 2U);
                    mc_dbg_716_qm_boot_src = 2U;
                    update_debug_vars();
                    return;
                }
                if (ee_st == EepromState::Done) {
                    const uint32_t magic     = unpack_uint32(&g_rec_buf[0]);
                    const uint16_t ver       = unpack_uint16(&g_rec_buf[4]);
                    const uint16_t len       = unpack_uint16(&g_rec_buf[6]);
                    const uint32_t crc_rec   = unpack_uint32(&g_rec_buf[88]);
                    const uint32_t crc_calc  = mc_crc32(g_rec_buf, kQuietCrcLen);

                    if ((magic != MC_QUIET_MAGIC) || (ver != MC_QUIET_FORMAT_VERSION) ||
                        (len != kQuietRecLen) || (crc_rec != crc_calc)) {
                        finish(3U, 3U);   // Record invalid
                        mc_dbg_716_qm_boot_src = 2U;
                        update_debug_vars();
                        return;
                    }

                    const uint8_t  en   = g_rec_buf[8];
                    const uint8_t  fpct = g_rec_buf[9];
                    const uint8_t  apct = g_rec_buf[10];
                    const uint16_t xye  = unpack_uint16(&g_rec_buf[12]);
                    const uint16_t z_s  = unpack_uint16(&g_rec_buf[14]);

                    if ((fpct < MC_QUIET_PCT_MIN) || (fpct > MC_QUIET_PCT_MAX) ||
                        (apct < MC_QUIET_PCT_MIN) || (apct > MC_QUIET_PCT_MAX)) {
                        finish(3U, 3U);
                        mc_dbg_716_qm_boot_src = 2U;
                        update_debug_vars();
                        return;
                    }
                    if (((xye != 0U) && ((xye < MC_IDLE_MIN_S) || (xye > MC_IDLE_MAX_S))) ||
                        ((z_s != 0U) && ((z_s < MC_IDLE_MIN_S) || (z_s > MC_IDLE_MAX_S)))) {
                        finish(3U, 3U);
                        mc_dbg_716_qm_boot_src = 2U;
                        update_debug_vars();
                        return;
                    }

                    // Validate bands
                    float temp_bands[3][3][2];
                    uint16_t b_offset = 16U;
                    bool bands_ok = true;
                    for (uint8_t a = 0U; a < 3U; ++a) {
                        for (uint8_t i = 0U; i < kQuietBandsPerAxis; ++i) {
                            const float lo = unpack_float(&g_rec_buf[b_offset]);
                            const float hi = unpack_float(&g_rec_buf[b_offset + 4U]);
                            b_offset += 8U;
                            if (isnan(lo) || isnan(hi)) { bands_ok = false; break; }
                            if ((lo == 0.0f) && (hi == 0.0f)) {
                                temp_bands[a][i][0] = 0.0f;
                                temp_bands[a][i][1] = 0.0f;
                            } else if ((lo >= MC_QUIET_BAND_MIN_MMPS) && (hi > lo) && (hi <= MC_QUIET_BAND_MAX_MMPS)) {
                                temp_bands[a][i][0] = lo;
                                temp_bands[a][i][1] = hi;
                            } else {
                                bands_ok = false;
                                break;
                            }
                        }
                        if (!bands_ok) { break; }
                    }

                    if (!bands_ok) {
                        finish(3U, 3U);
                        mc_dbg_716_qm_boot_src = 2U;
                        update_debug_vars();
                        return;
                    }

                    // Apply loaded valid settings
                    g_enabled    = (en != 0U);
                    g_feed_pct   = fpct;
                    g_acc_pct    = apct;
                    g_idle_xye_s = xye;
                    g_idle_z_s   = z_s;
                    memcpy(g_bands, temp_bands, sizeof(g_bands));

                    finish(2U, 1U);   // Success
                    mc_dbg_716_qm_boot_src = 1U;
                    update_debug_vars();
                    return;
                }
            }
            return;
        }

        if ((g_job == Job::Save) || (g_job == Job::Clear)) {
            if (g_substep == SubStep::WaitStart) {
                if ((mc_settings_state() == SettingsState::Busy) || (ee_st == EepromState::Busy)) { return; }
                if (mc_eeprom_write_start(MC_QUIET_ADDR, g_wbuf, kQuietRecLen)) {
                    g_substep = SubStep::WaitEepromWrite;
                }
                return;
            }
            if (g_substep == SubStep::WaitEepromWrite) {
                if (ee_st == EepromState::Busy) { return; }
                if (ee_st == EepromState::Error) { finish(3U, 2U); update_debug_vars(); return; }
                if (ee_st == EepromState::Done) {
                    if (g_job == Job::Clear) { finish(2U, 1U); update_debug_vars(); return; }
                    g_substep = SubStep::WaitVerifyStart;
                }
                return;
            }
            if (g_substep == SubStep::WaitVerifyStart) {
                if (ee_st == EepromState::Busy) { return; }
                if (mc_eeprom_read_start(MC_QUIET_ADDR, g_rec_buf, kQuietRecLen)) {
                    g_substep = SubStep::WaitVerifyRead;
                }
                return;
            }
            if (g_substep == SubStep::WaitVerifyRead) {
                if (ee_st == EepromState::Busy) { return; }
                if (ee_st == EepromState::Error) { finish(3U, 2U); update_debug_vars(); return; }
                if (ee_st == EepromState::Done) {
                    if (memcmp(g_rec_buf, g_wbuf, kQuietRecLen) != 0) {
                        finish(3U, 4U);   // Verify failed
                    } else {
                        finish(2U, 1U);   // Save success
                    }
                    update_debug_vars();
                }
                return;
            }
        }
    }

    update_debug_vars();
}

bool mc_quiet_enabled_get() {
    return g_enabled;
}

void mc_quiet_enabled_set(bool on) {
    g_enabled = on;
    update_debug_vars();
}

uint8_t mc_quiet_feed_pct_get() {
    return g_feed_pct;
}

uint8_t mc_quiet_acc_pct_get() {
    return g_acc_pct;
}

bool mc_quiet_pct_set(uint8_t feed_pct, uint8_t acc_pct) {
    if ((feed_pct < MC_QUIET_PCT_MIN) || (feed_pct > MC_QUIET_PCT_MAX) ||
        (acc_pct < MC_QUIET_PCT_MIN) || (acc_pct > MC_QUIET_PCT_MAX)) {
        return false;
    }
    g_feed_pct = feed_pct;
    g_acc_pct  = acc_pct;
    update_debug_vars();
    return true;
}

float mc_quiet_feed_eff(uint8_t axis) {
    const float base_feed = mc_mlim_feed_get(axis);
    if (!g_enabled || (axis > 2U)) {
        return base_feed;
    }
    return base_feed * (static_cast<float>(g_feed_pct) / 100.0f);
}

float mc_quiet_acc_eff(uint8_t kind) {
    const float base_acc = mc_mlim_acc_get(kind);
    if (!g_enabled) {
        return base_acc;
    }
    return base_acc * (static_cast<float>(g_acc_pct) / 100.0f);
}

bool mc_quiet_band_set(uint8_t axis, uint8_t idx, float lo_mms, float hi_mms) {
    if ((axis > 2U) || (idx >= kQuietBandsPerAxis)) {
        return false;
    }
    if (isnan(lo_mms) || isnan(hi_mms)) {
        return false;
    }
    if ((lo_mms == 0.0f) && (hi_mms == 0.0f)) {
        g_bands[axis][idx][0] = 0.0f;
        g_bands[axis][idx][1] = 0.0f;
        return true;
    }
    if ((lo_mms >= MC_QUIET_BAND_MIN_MMPS) && (hi_mms > lo_mms) && (hi_mms <= MC_QUIET_BAND_MAX_MMPS)) {
        g_bands[axis][idx][0] = lo_mms;
        g_bands[axis][idx][1] = hi_mms;
        return true;
    }
    return false;
}

bool mc_quiet_band_get(uint8_t axis, uint8_t idx, float& lo_mms, float& hi_mms) {
    if ((axis > 2U) || (idx >= kQuietBandsPerAxis)) {
        lo_mms = 0.0f;
        hi_mms = 0.0f;
        return false;
    }
    lo_mms = g_bands[axis][idx][0];
    hi_mms = g_bands[axis][idx][1];
    return true;
}

void mc_quiet_bands_clear() {
    memset(g_bands, 0, sizeof(g_bands));
}

float mc_quiet_band_limit(float v_mms, const float axis_mm[3], float len_mm) {
    if (!g_enabled || !(len_mm > 0.0f)) {
        return v_mms;
    }

    float current_v = v_mms;
    const float min_feed = mc_mlim_minfeed_get();

    for (uint8_t iter = 0U; iter < 3U; ++iter) {
        float min_new_v = current_v;
        bool band_found = false;
        uint8_t hit_axis = 255U;
        float hit_from_v = 0.0f;

        for (uint8_t a = 0U; a < 3U; ++a) {
            if (!(axis_mm[a] > 0.0f)) { continue; }
            const float v_axis = current_v * (axis_mm[a] / len_mm);
            for (uint8_t i = 0U; i < kQuietBandsPerAxis; ++i) {
                const float lo = g_bands[a][i][0];
                const float hi = g_bands[a][i][1];
                if ((lo > 0.0f) && (hi > lo) && (v_axis >= lo) && (v_axis <= hi)) {
                    const float target_axis_v = lo * (100.0f - static_cast<float>(MC_QUIET_BAND_MARGIN_PCT)) / 100.0f;
                    const float cand_v = target_axis_v * (len_mm / axis_mm[a]);
                    if (cand_v < min_feed) {
                        mc_dbg_722_bd_skipped_cnt = mc_dbg_722_bd_skipped_cnt + 1U;
                    } else if (cand_v < min_new_v) {
                        min_new_v = cand_v;
                        band_found = true;
                        hit_axis = a;
                        hit_from_v = v_axis;
                    }
                }
            }
        }

        if (!band_found) {
            break;
        }

        mc_dbg_718_bd_applied_cnt = mc_dbg_718_bd_applied_cnt + 1U;
        mc_dbg_719_bd_last_axis   = hit_axis;
        mc_dbg_720_bd_last_from_x1000 = static_cast<int32_t>(hit_from_v * 1000.0f + 0.5f);
        const float new_v_axis = min_new_v * (axis_mm[hit_axis] / len_mm);
        mc_dbg_721_bd_last_to_x1000   = static_cast<int32_t>(new_v_axis * 1000.0f + 0.5f);

        current_v = min_new_v;
    }

    return current_v;
}

bool mc_quiet_idle_set(uint16_t xye_s, uint16_t z_s) {
    if (((xye_s != 0U) && ((xye_s < MC_IDLE_MIN_S) || (xye_s > MC_IDLE_MAX_S))) ||
        ((z_s != 0U) && ((z_s < MC_IDLE_MIN_S) || (z_s > MC_IDLE_MAX_S)))) {
        return false;
    }
    g_idle_xye_s = xye_s;
    g_idle_z_s   = z_s;
    update_debug_vars();
    return true;
}

uint16_t mc_quiet_idle_xye_s_get() {
    return g_idle_xye_s;
}

uint16_t mc_quiet_idle_z_s_get() {
    return g_idle_z_s;
}

bool mc_quiet_load_start() {
    if (start_blocked()) { return false; }
    begin(Job::Load);
    return true;
}

bool mc_quiet_save_start() {
    if (start_blocked()) { return false; }
    memset(g_wbuf, 0, sizeof(g_wbuf));
    pack_uint32(&g_wbuf[0], MC_QUIET_MAGIC);
    pack_uint16(&g_wbuf[4], static_cast<uint16_t>(MC_QUIET_FORMAT_VERSION));
    pack_uint16(&g_wbuf[6], kQuietRecLen);
    g_wbuf[8]  = g_enabled ? 1U : 0U;
    g_wbuf[9]  = g_feed_pct;
    g_wbuf[10] = g_acc_pct;
    g_wbuf[11] = 0U;   // Reserved
    pack_uint16(&g_wbuf[12], g_idle_xye_s);
    pack_uint16(&g_wbuf[14], g_idle_z_s);

    uint16_t b_offset = 16U;
    for (uint8_t a = 0U; a < 3U; ++a) {
        for (uint8_t i = 0U; i < kQuietBandsPerAxis; ++i) {
            pack_float(&g_wbuf[b_offset], g_bands[a][i][0]);
            pack_float(&g_wbuf[b_offset + 4U], g_bands[a][i][1]);
            b_offset += 8U;
        }
    }

    pack_uint32(&g_wbuf[88], mc_crc32(g_wbuf, kQuietCrcLen));
    begin(Job::Save);
    return true;
}

bool mc_quiet_clear_start() {
    if (start_blocked()) { return false; }
    memset(g_wbuf, 0, sizeof(g_wbuf));   // magic 0 = invalid record
    begin(Job::Clear);
    return true;
}

uint8_t mc_quiet_state()  { return g_state; }
uint8_t mc_quiet_result() { return g_result; }

}  // namespace mc
