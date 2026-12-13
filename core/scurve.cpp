// پیاده‌سازی S-curve (بند ۱۴.۲) + متغیرهای دیباگ ۵۸۷ تا ۵۹۲.
#include "scurve.h"

extern "C" {
volatile uint32_t mc_dbg_587_sc_enable        = MC_SCURVE_DEFAULT; // خواندنی: 1 = S-curve روشن
volatile uint32_t mc_dbg_588_sc_peak_acc_x10 = 0; // خواندنی: بیشینه شتاب اندازه‌گیری‌شده آخرین بلوک S-curve (mm/s² * 10)
volatile uint32_t mc_dbg_589_sc_blocks       = 0; // خواندنی: تعداد بلوک‌هایی که با S-curve اجرا شدند
volatile uint32_t mc_dbg_590_sc_last_nacc    = 0; // خواندنی: n_acc آخرین بلوک S-curve
volatile uint32_t mc_dbg_591_sc_last_ndec    = 0; // خواندنی: n_dec آخرین بلوک S-curve
volatile uint32_t mc_dbg_592_sc_short_cnt   = 0; // خواندنی: تعداد بلوک‌هایی که چون خیلی کوتاه بودند دوزنقه‌ای ماندند
}

namespace mc {
namespace {

bool g_scurve_enabled = (MC_SCURVE_DEFAULT != 0);

}  // namespace

void mc_scurve_init() {
    g_scurve_enabled = (MC_SCURVE_DEFAULT != 0);
    mc_dbg_587_sc_enable        = g_scurve_enabled ? 1U : 0U;
    mc_dbg_588_sc_peak_acc_x10 = 0U;
    mc_dbg_589_sc_blocks       = 0U;
    mc_dbg_590_sc_last_nacc    = 0U;
    mc_dbg_591_sc_last_ndec    = 0U;
    mc_dbg_592_sc_short_cnt   = 0U;
}

bool mc_scurve_enabled_get() {
    return g_scurve_enabled;
}

void mc_scurve_enabled_set(bool enable) {
    g_scurve_enabled = enable;
    mc_dbg_587_sc_enable = enable ? 1U : 0U;
}

void mc_scurve_poll() {
    mc_dbg_587_sc_enable = g_scurve_enabled ? 1U : 0U;
}

}  // namespace mc
