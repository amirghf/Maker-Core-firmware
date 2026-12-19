// Quiet mode settings, EEPROM persistence, resonance speed limit bands, and idle times (steps 16.2, 16.3, 16.4).
// No ST headers are included here.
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
volatile uint32_t mc_dbg_709_qm_enabled               = 0; // Read-only: 1 = quiet mode enabled
volatile uint32_t mc_dbg_710_qm_feed_pct             = 60; // Read-only: feedrate percentage
volatile uint32_t mc_dbg_711_qm_acc_pct              = 50; // Read-only: accel percentage
volatile int32_t  mc_dbg_712_qm_eff_feed_x_x1000     = 0; // Read-only: effective speed of X (mm/s * 1000)
volatile int32_t  mc_dbg_713_qm_eff_acc_print_x1000  = 0; // Read-only: effective print accel (mm/s2 * 1000)
volatile uint32_t mc_dbg_714_qm_store_state          = 0; // Read-only: 0 idle, 1 in progress, 2 done, 3 error
volatile uint32_t mc_dbg_715_qm_store_result         = 0; // Read-only: 0 none, 1 success, 2 EEPROM timeout, 3 record invalid, 4 verify failed
volatile uint32_t mc_dbg_716_qm_boot_src             = 0; // Read-only: 0 default, 1 EEPROM, 2 error (default used)
volatile uint32_t mc_dbg_717_qm_clear_force          = 0; // Writable: 1 = invalidate EEPROM record (self-clears to 0)

volatile uint32_t mc_dbg_718_bd_applied_cnt           = 0; // Read-only: count of blocks whose speed was lowered by band
volatile uint32_t mc_dbg_719_bd_last_axis             = 255; // Read-only: axis of last band application (0=X, 1=Y, 2=Z, 255=none)
volatile int32_t  mc_dbg_720_bd_last_from_x1000       = 0; // Read-only: axis speed before reduction (mm/s * 1000)
volatile int32_t  mc_dbg_721_bd_last_to_x1000         = 0; // Read-only: axis speed after reduction (mm/s * 1000)
volatile uint32_t mc_dbg_722_bd_skipped_cnt           = 0; // Read-only: count of skipped band applications

volatile uint32_t mc_dbg_725_id_xye_s                = 60; // Read-only: current XYE idle timeout (seconds)
volatile uint32_t mc_dbg_726_id_z_s                  = 0;  // Read-only: current Z idle timeout (seconds)
}

namespace mc {
namespace {

enum class Job : uint8_t { None = 0, Load = 1, Save = 2, Clear = 3 };
enum class SubStep : uint8_t { WaitStart = 0, WaitEepromWrite = 1, WaitEepromRead = 2, WaitVerifyStart = 3, WaitVerifyRead = 4 };

constexpr uint16_t kRecAddr = MC_QUIET_ADDR;
constexpr uint16_t kRecLen  = 92U;  // Record length (bytes)
constexpr uint16_t kCrcLen  = 88U;  // CRC calculated over first 88 bytes

bool     g_enabled    = (MC_QUIET_DEFAULT_ENABLED != 0);
uint8_t  g_feed_pct   = MC_QUIET_FEED_PCT_DEFAULT;
uint8_t  g_acc_pct    = MC_QUIET_ACC_PCT_DEFAULT;
uint16_t g_idle_xye_s = MC_QUIET_IDLE_XYE_S_DEFAULT;
uint16_t g_idle_z_s   = MC_QUIET_IDLE_Z_S_DEFAULT;

float    g_bands[3][3][2] = {};   // [axis 0..2][idx 0..2][0=lo, 1=hi]

Job      g_job        = Job::None;
uint8_t  g_state      = 0U;   // 0 idle, 1 in progress, 2 success, 3 error
uint8_t  g_result     = 0U;
SubStep  g_substep    = SubStep::WaitStart;
uint32_t g_t_start    = 0U;
bool     g_boot_tried = false;

uint8_t  g_rec_buf[kRecLen];
uint8_t  g_wbuf[kRecLen];

void pack_uint16(uint8_t* dst, uint16_t val) {
    dst[0] = static_cast<uint8_t>(val & 0xFFU);
    dst[1] = static_cast<uint8_t>((val >> 8) & 0xFFU);
}

uint16_t unpack_uint16(const uint8_t* src) {
    return static_cast<uint16_t>(src[0]) |
          (static_cast<uint16_t>(src[1]) << 8);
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
    uint32_t u = unpack_uint32(src);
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

}  // namespace

void mc_quiet_init() {
    g_enabled    = (MC_QUIET_DEFAULT_ENABLED != 0);
    g_feed_pct   = MC_QUIET_FEED_PCT_DEFAULT;
    g_acc_pct    = MC_QUIET_ACC_PCT_DEFAULT;
    g_idle_xye_s = MC_QUIET_IDLE_XYE_S_DEFAULT;
    g_idle_z_s   = MC_QUIET_IDLE_Z_S_DEFAULT;
    memset(g_bands, 0, sizeof(g_bands));

    g_job        = Job::None;
    g_state      = 0U;
    g_result     = 0U;
    g_substep    = SubStep::WaitStart;
    g_t_start    = 0U;
    g_boot_tried = false;

    mc_dbg_709_qm_enabled              = g_enabled ? 1U : 0U;
    mc_dbg_710_qm_feed_pct            = g_feed_pct;
    mc_dbg_711_qm_acc_pct             = g_acc_pct;
    mc_dbg_712_qm_eff_feed_x_x1000    = 0;
    mc_dbg_713_qm_eff_acc_print_x1000 = 0;
    mc_dbg_714_qm_store_state         = 0U;
    mc_dbg_715_qm_store_result        = 0U;
    mc_dbg_716_qm_boot_src            = 0U;
    mc_dbg_717_qm_clear_force         = 0U;

    mc_dbg_718_bd_applied_cnt          = 0U;
    mc_dbg_719_bd_last_axis            = 255U;
    mc_dbg_720_bd_last_from_x1000      = 0;
    mc_dbg_721_bd_last_to_x1000        = 0;
    mc_dbg_722_bd_skipped_cnt          = 0U;

    mc_dbg_725_id_xye_s               = g_idle_xye_s;
    mc_dbg_726_id_z_s                 = g_idle_z_s;
}

void mc_quiet_defaults() {
    g_enabled    = (MC_QUIET_DEFAULT_ENABLED != 0);
    g_feed_pct   = MC_QUIET_FEED_PCT_DEFAULT;
    g_acc_pct    = MC_QUIET_ACC_PCT_DEFAULT;
    g_idle_xye_s = MC_QUIET_IDLE_XYE_S_DEFAULT;
    g_idle_z_s   = MC_QUIET_IDLE_Z_S_DEFAULT;
    memset(g_bands, 0, sizeof(g_bands));
}

bool mc_quiet_enabled_get() { return g_enabled; }
void mc_quiet_enabled_set(bool on) { g_enabled = on; }

uint8_t mc_quiet_feed_pct_get() { return g_feed_pct; }
uint8_t mc_quiet_acc_pct_get()  { return g_acc_pct; }

bool mc_quiet_pct_set(uint8_t feed_pct, uint8_t acc_pct) {
    if ((feed_pct < MC_QUIET_PCT_MIN) || (feed_pct > MC_QUIET_PCT_MAX)) { return false; }
    if ((acc_pct < MC_QUIET_PCT_MIN) || (acc_pct > MC_QUIET_PCT_MAX)) { return false; }
    g_feed_pct = feed_pct;
    g_acc_pct  = acc_pct;
    return true;
}

float mc_quiet_feed_eff(uint8_t axis) {
    const float base = mc_mlim_feed_get(axis);
    if (g_enabled && (axis < 3U)) {
        return base * (static_cast<float>(g_feed_pct) / 100.0f);
    }
    return base;
}

float mc_quiet_acc_eff(uint8_t kind) {
    const float base = mc_mlim_acc_get(kind);
    if (g_enabled) {
        return base * (static_cast<float>(g_acc_pct) / 100.0f);
    }
    return base;
}

// 16.3 Band functions
bool mc_quiet_band_set(uint8_t axis, uint8_t idx, float lo_mms, float hi_mms) {
    if ((axis > 2U) || (idx >= kQuietBandsPerAxis)) { return false; }
    if ((lo_mms == 0.0f) && (hi_mms == 0.0f)) {
        g_bands[axis][idx][0] = 0.0f;
        g_bands[axis][idx][1] = 0.0f;
        return true;
    }
    if (isnan(lo_mms) || isnan(hi_mms)) { return false; }
    if (!((lo_mms >= MC_QUIET_BAND_MIN_MMPS) && (lo_mms < hi_mms) && (hi_mms <= MC_QUIET_BAND_MAX_MMPS))) {
        return false;
    }
    g_bands[axis][idx][0] = lo_mms;
    g_bands[axis][idx][1] = hi_mms;
    return true;
}

bool mc_quiet_band_get(uint8_t axis, uint8_t idx, float& lo_mms, float& hi_mms) {
    if ((axis > 2U) || (idx >= kQuietBandsPerAxis)) { return false; }
    lo_mms = g_bands[axis][idx][0];
    hi_mms = g_bands[axis][idx][1];
    return true;
}

void mc_quiet_bands_clear() {
    memset(g_bands, 0, sizeof(g_bands));
}

float mc_quiet_band_limit(float v_mms, const float axis_mm[3], float len_mm) {
    if (!g_enabled || !(v_mms > 0.0f) || !(len_mm > 0.0f)) {
        return v_mms;
    }

    const float min_feed = mc_mlim_minfeed_get();

    for (uint8_t iter = 0U; iter < 3U; ++iter) {
        bool changed = false;
        for (uint8_t i = 0U; i < 3U; ++i) {
            if (axis_mm[i] > 0.0f) {
                const float v_axis = v_mms * (axis_mm[i] / len_mm);
                for (uint8_t idx = 0U; idx < kQuietBandsPerAxis; ++idx) {
                    const float lo = g_bands[i][idx][0];
                    const float hi = g_bands[i][idx][1];
                    if ((lo != 0.0f || hi != 0.0f) && (v_axis >= lo) && (v_axis <= hi)) {
                        const float target_axis = lo * ((100.0f - static_cast<float>(MC_QUIET_BAND_MARGIN_PCT)) / 100.0f);
                        const float v_mms_new   = target_axis * (len_mm / axis_mm[i]);
                        if (v_mms_new < min_feed) {
                            mc_dbg_722_bd_skipped_cnt += 1U;
                        } else if (v_mms_new < v_mms) {
                            v_mms = v_mms_new;
                            mc_dbg_718_bd_applied_cnt += 1U;
                            mc_dbg_719_bd_last_axis        = i;
                            mc_dbg_720_bd_last_from_x1000  = lroundf(v_axis * 1000.0f);
                            mc_dbg_721_bd_last_to_x1000    = lroundf(target_axis * 1000.0f);
                            changed = true;
                        }
                    }
                }
            }
        }
        if (!changed) { break; }
    }
    return v_mms;
}

// 16.4 Idle functions
bool mc_quiet_idle_set(uint16_t xye_s, uint16_t z_s) {
    if ((xye_s != 0U) && ((xye_s < MC_IDLE_MIN_S) || (xye_s > MC_IDLE_MAX_S))) { return false; }
    if ((z_s != 0U) && ((z_s < MC_IDLE_MIN_S) || (z_s > MC_IDLE_MAX_S))) { return false; }
    g_idle_xye_s = xye_s;
    g_idle_z_s   = z_s;
    return true;
}

uint16_t mc_quiet_idle_xye_s_get() { return g_idle_xye_s; }
uint16_t mc_quiet_idle_z_s_get()   { return g_idle_z_s; }

// Non-blocking EEPROM state machine
void mc_quiet_poll() {
    if (mc_dbg_717_qm_clear_force != 0U) {
        mc_dbg_717_qm_clear_force = 0U;
        (void)mc_quiet_clear_start();
    }

    mc_dbg_709_qm_enabled              = g_enabled ? 1U : 0U;
    mc_dbg_710_qm_feed_pct            = g_feed_pct;
    mc_dbg_711_qm_acc_pct             = g_acc_pct;
    mc_dbg_712_qm_eff_feed_x_x1000    = lroundf(mc_quiet_feed_eff(0U) * 1000.0f);
    mc_dbg_713_qm_eff_acc_print_x1000 = lroundf(mc_quiet_acc_eff(0U) * 1000.0f);
    mc_dbg_714_qm_store_state         = g_state;
    mc_dbg_715_qm_store_result        = g_result;
    mc_dbg_725_id_xye_s               = g_idle_xye_s;
    mc_dbg_726_id_z_s                 = g_idle_z_s;

    if (!g_boot_tried && (g_state == 0U)) {
        if (!start_blocked()) {
            g_boot_tried = true;
            (void)mc_quiet_load_start();
        }
    }

    if (g_state != 1U) { return; }

    if (mc_time_elapsed_ms(g_t_start, MC_QUIET_TIMEOUT_MS)) {
        if (g_boot_tried && (mc_dbg_716_qm_boot_src == 0U)) {
            mc_dbg_716_qm_boot_src = 2U;
        }
        finish(3U, 2U);
        return;
    }

    const EepromState ee_st = mc_eeprom_state();

    if (g_job == Job::Load) {
        if (g_substep == SubStep::WaitStart) {
            if ((mc_settings_state() == SettingsState::Busy) || (ee_st == EepromState::Busy)) { return; }
            if (mc_eeprom_read_start(kRecAddr, g_rec_buf, kRecLen)) {
                g_substep = SubStep::WaitEepromRead;
            }
            return;
        }
        if (g_substep == SubStep::WaitEepromRead) {
            if (ee_st == EepromState::Busy) { return; }
            if (ee_st == EepromState::Error) {
                if (g_boot_tried && (mc_dbg_716_qm_boot_src == 0U)) { mc_dbg_716_qm_boot_src = 2U; }
                finish(3U, 2U);
                return;
            }
            if (ee_st == EepromState::Done) {
                const uint32_t magic    = unpack_uint32(&g_rec_buf[0]);
                const uint16_t ver      = unpack_uint16(&g_rec_buf[4]);
                const uint16_t len      = unpack_uint16(&g_rec_buf[6]);
                const uint32_t crc_rec  = unpack_uint32(&g_rec_buf[88]);
                const uint32_t crc_calc = mc_crc32(g_rec_buf, kCrcLen);

                if ((magic != MC_QUIET_MAGIC) || (ver != MC_QUIET_FORMAT_VERSION) ||
                    (len != kRecLen) || (crc_rec != crc_calc)) {
                    if (g_boot_tried && (mc_dbg_716_qm_boot_src == 0U)) { mc_dbg_716_qm_boot_src = 2U; }
                    finish(3U, 3U);
                    return;
                }

                const uint8_t  en   = g_rec_buf[8];
                const uint8_t  feed = g_rec_buf[9];
                const uint8_t  acc  = g_rec_buf[10];
                const uint16_t xye  = unpack_uint16(&g_rec_buf[12]);
                const uint16_t z    = unpack_uint16(&g_rec_buf[14]);

                if ((feed < MC_QUIET_PCT_MIN) || (feed > MC_QUIET_PCT_MAX) ||
                    (acc < MC_QUIET_PCT_MIN)  || (acc > MC_QUIET_PCT_MAX) ||
                    ((xye != 0U) && ((xye < MC_IDLE_MIN_S) || (xye > MC_IDLE_MAX_S))) ||
                    ((z != 0U)   && ((z < MC_IDLE_MIN_S)   || (z > MC_IDLE_MAX_S)))) {
                    if (g_boot_tried && (mc_dbg_716_qm_boot_src == 0U)) { mc_dbg_716_qm_boot_src = 2U; }
                    finish(3U, 3U);
                    return;
                }

                float temp_bands[3][3][2];
                uint16_t offset = 16U;
                bool bands_valid = true;
                for (uint8_t a = 0U; a < 3U; ++a) {
                    for (uint8_t idx = 0U; idx < 3U; ++idx) {
                        const float lo = unpack_float(&g_rec_buf[offset]);
                        const float hi = unpack_float(&g_rec_buf[offset + 4U]);
                        offset += 8U;
                        if ((lo == 0.0f) && (hi == 0.0f)) {
                            temp_bands[a][idx][0] = 0.0f;
                            temp_bands[a][idx][1] = 0.0f;
                        } else if (!isnan(lo) && !isnan(hi) && (lo >= MC_QUIET_BAND_MIN_MMPS) && (lo < hi) && (hi <= MC_QUIET_BAND_MAX_MMPS)) {
                            temp_bands[a][idx][0] = lo;
                            temp_bands[a][idx][1] = hi;
                        } else {
                            bands_valid = false;
                            break;
                        }
                    }
                    if (!bands_valid) { break; }
                }

                if (!bands_valid) {
                    if (g_boot_tried && (mc_dbg_716_qm_boot_src == 0U)) { mc_dbg_716_qm_boot_src = 2U; }
                    finish(3U, 3U);
                    return;
                }

                g_enabled    = (en != 0U);
                g_feed_pct   = feed;
                g_acc_pct    = acc;
                g_idle_xye_s = xye;
                g_idle_z_s   = z;
                memcpy(g_bands, temp_bands, sizeof(g_bands));

                if (g_boot_tried && (mc_dbg_716_qm_boot_src == 0U)) {
                    mc_dbg_716_qm_boot_src = 1U;
                }
                finish(2U, 1U);
                return;
            }
        }
        return;
    }

    if ((g_job == Job::Save) || (g_job == Job::Clear)) {
        if (g_substep == SubStep::WaitStart) {
            if ((mc_settings_state() == SettingsState::Busy) || (ee_st == EepromState::Busy)) { return; }
            if (mc_eeprom_write_start(kRecAddr, g_wbuf, kRecLen)) {
                g_substep = SubStep::WaitEepromWrite;
            }
            return;
        }
        if (g_substep == SubStep::WaitEepromWrite) {
            if (ee_st == EepromState::Busy) { return; }
            if (ee_st == EepromState::Error) { finish(3U, 2U); return; }
            if (ee_st == EepromState::Done) {
                if (g_job == Job::Clear) { finish(2U, 1U); return; }
                g_substep = SubStep::WaitVerifyStart;
            }
            return;
        }
        if (g_substep == SubStep::WaitVerifyStart) {
            if (ee_st == EepromState::Busy) { return; }
            if (mc_eeprom_read_start(kRecAddr, g_rec_buf, kRecLen)) {
                g_substep = SubStep::WaitVerifyRead;
            }
            return;
        }
        if (g_substep == SubStep::WaitVerifyRead) {
            if (ee_st == EepromState::Busy) { return; }
            if (ee_st == EepromState::Error) { finish(3U, 2U); return; }
            if (ee_st == EepromState::Done) {
                if (memcmp(g_rec_buf, g_wbuf, kRecLen) != 0) { finish(3U, 4U); return; }
                finish(2U, 1U);
            }
            return;
        }
    }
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
    pack_uint16(&g_wbuf[6], kRecLen);
    g_wbuf[8]  = g_enabled ? 1U : 0U;
    g_wbuf[9]  = g_feed_pct;
    g_wbuf[10] = g_acc_pct;
    g_wbuf[11] = 0U; // reserved
    pack_uint16(&g_wbuf[12], g_idle_xye_s);
    pack_uint16(&g_wbuf[14], g_idle_z_s);

    uint16_t offset = 16U;
    for (uint8_t a = 0U; a < 3U; ++a) {
        for (uint8_t idx = 0U; idx < 3U; ++idx) {
            pack_float(&g_wbuf[offset], g_bands[a][idx][0]);
            pack_float(&g_wbuf[offset + 4U], g_bands[a][idx][1]);
            offset += 8U;
        }
    }

    pack_uint32(&g_wbuf[88], mc_crc32(g_wbuf, kCrcLen));
    begin(Job::Save);
    return true;
}

bool mc_quiet_clear_start() {
    if (start_blocked()) { return false; }
    memset(g_wbuf, 0, sizeof(g_wbuf));
    begin(Job::Clear);
    return true;
}

uint8_t mc_quiet_state()  { return g_state; }
uint8_t mc_quiet_result() { return g_result; }

}  // namespace mc
