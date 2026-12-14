// Filament sensor driver with debounce filtering and runout detection (step 8.16.4 and 9.3).
// No ST header is included here. Only uses hal_gpio.h and hal_time.h.
#include "filament_sensor.h"
#include "../hal/hal_gpio.h"
#include "../hal/hal_time.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_406_fil_raw       = 0;
volatile uint32_t mc_dbg_407_fil_empty     = 0;
volatile uint32_t mc_dbg_408_fil_edges     = 0;
volatile uint32_t mc_dbg_456_fil_run_en   = 0;
volatile uint32_t mc_dbg_457_fil_run_edges = 0;
}

namespace mc {
namespace {

bool     g_inited         = false;
bool     g_raw_level      = false;   // Raw pin level in previous cycle
bool     g_stable_level   = false;   // Confirmed stable level after debounce
uint32_t g_last_change_ms = 0U;      // Time of last raw pin level change
uint32_t g_edge_cnt       = 0U;      // Number of stable level changes
bool     g_runout_pending = false;   // Pending filament runout event flag

}  // namespace

void mc_filament_init() {
    PinMode mode = PinMode::InputPullUp;
#if defined(MC_UI_FIL_PULL_MODE)
#if (MC_UI_FIL_PULL_MODE == 0)
    mode = PinMode::Input;
#elif (MC_UI_FIL_PULL_MODE == 2)
    mode = PinMode::InputPullDown;
#else
    mode = PinMode::InputPullUp;
#endif
#endif

    mc_gpio_set_mode(PinId::FilamentSensor, mode);

    const bool raw = mc_gpio_read(PinId::FilamentSensor);
    g_raw_level      = raw;
    g_stable_level   = raw;
    g_last_change_ms = mc_millis();
    g_edge_cnt       = 0U;
    g_runout_pending = false;   // Do not log event during init (step 9.3)
    g_inited         = true;

    mc_dbg_456_fil_run_en   = MC_FILRUN_ENABLE_DEFAULT;
    mc_dbg_457_fil_run_edges = 0U;

    const int stable_int = raw ? 1 : 0;
    const bool is_empty  = (stable_int == MC_UI_FIL_EMPTY_LEVEL);

    mc_dbg_406_fil_raw   = raw ? 1U : 0U;
    mc_dbg_407_fil_empty = is_empty ? 1U : 0U;
    mc_dbg_408_fil_edges = 0U;
}

void mc_filament_poll() {
    if (!g_inited) { return; }

    const bool raw = mc_gpio_read(PinId::FilamentSensor);
    const uint32_t now_ms = mc_millis();

    if (raw != g_raw_level) {
        g_raw_level      = raw;
        g_last_change_ms = now_ms;
    } else {
        if ((now_ms - g_last_change_ms) >= static_cast<uint32_t>(MC_UI_FIL_DEBOUNCE_MS)) {
            if (raw != g_stable_level) {
                const int prev_int  = g_stable_level ? 1 : 0;
                const int new_int   = raw ? 1 : 0;
                const bool was_empty = (prev_int == MC_UI_FIL_EMPTY_LEVEL);
                const bool is_empty  = (new_int == MC_UI_FIL_EMPTY_LEVEL);

                g_stable_level = raw;
                g_edge_cnt     = g_edge_cnt + 1U;

                // Register runout moment: transition from "filament present" to "filament empty"
                if (!was_empty && is_empty) {
                    mc_dbg_457_fil_run_edges = mc_dbg_457_fil_run_edges + 1U;
                    if (mc_filament_runout_enabled()) {
                        g_runout_pending = true;
                    }
                }
            }
        }
    }

    const int stable_int = g_stable_level ? 1 : 0;
    const bool is_empty  = (stable_int == MC_UI_FIL_EMPTY_LEVEL);

    mc_dbg_406_fil_raw   = raw ? 1U : 0U;
    mc_dbg_407_fil_empty = is_empty ? 1U : 0U;
    mc_dbg_408_fil_edges = g_edge_cnt;
}

bool mc_filament_empty() {
    const int stable_int = g_stable_level ? 1 : 0;
    return (stable_int == MC_UI_FIL_EMPTY_LEVEL);
}

bool mc_filament_runout_enabled() {
    return (mc_dbg_456_fil_run_en != 0U);
}

bool mc_filament_runout_take() {
    if (g_runout_pending) {
        g_runout_pending = false;
        return true;
    }
    return false;
}

}  // namespace mc
