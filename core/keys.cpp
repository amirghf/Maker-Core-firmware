// Physical START and STOP keys (step 12.10).
// No ST header is included here.
#include "keys.h"
#include "print_ctrl.h"
#include "../hal/hal_gpio.h"
#include "../hal/hal_time.h"
#include "../config/mc_config.h"

extern "C" {
volatile uint32_t mc_dbg_551_key_start_cnt = 0U; // Read-only: accepted START key press count
volatile uint32_t mc_dbg_552_key_stop_cnt  = 0U; // Read-only: accepted STOP key press count
volatile uint32_t mc_dbg_553_key_start_lvl = 1U; // Read-only: raw START pin level (0 = pressed)
volatile uint32_t mc_dbg_554_key_stop_lvl  = 1U; // Read-only: raw STOP pin level (0 = pressed)
}

namespace mc {
namespace {

static uint32_t g_boot_ms          = 0U;
static uint32_t g_activity_seq     = 0U;

static bool     g_start_raw_state  = false;
static bool     g_start_deb_state  = false;
static uint32_t g_start_chg_ms     = 0U;
static bool     g_start_boot_held  = true;

static bool     g_stop_raw_state   = false;
static bool     g_stop_deb_state   = false;
static uint32_t g_stop_chg_ms      = 0U;
static bool     g_stop_boot_held   = true;

}  // namespace

void mc_keys_init() {
    mc_gpio_set_mode(PinId::KeyStart, PinMode::InputPullUp);
    mc_gpio_set_mode(PinId::KeyStop, PinMode::InputPullUp); // STOP key (MW-X1 board has pull-down; enable internal pull-up)

    g_boot_ms      = mc_millis();
    g_activity_seq = 0U;

    const bool start_pressed = !mc_gpio_read(PinId::KeyStart);
    g_start_raw_state = start_pressed;
    g_start_deb_state = start_pressed;
    g_start_chg_ms    = g_boot_ms;
    g_start_boot_held = start_pressed;

    const bool stop_pressed = !mc_gpio_read(PinId::KeyStop);
    g_stop_raw_state  = stop_pressed;
    g_stop_deb_state  = stop_pressed;
    g_stop_chg_ms     = g_boot_ms;
    g_stop_boot_held  = stop_pressed;

    mc_dbg_551_key_start_cnt = 0U;
    mc_dbg_552_key_stop_cnt  = 0U;
    mc_dbg_553_key_start_lvl = start_pressed ? 0U : 1U;
    mc_dbg_554_key_stop_lvl  = stop_pressed ? 0U : 1U;
}

uint32_t mc_keys_activity_seq() {
    return g_activity_seq;
}

void mc_keys_poll() {
    const uint32_t now = mc_millis();

    const bool start_raw = !mc_gpio_read(PinId::KeyStart);
    const bool stop_raw  = !mc_gpio_read(PinId::KeyStop);

    mc_dbg_553_key_start_lvl = start_raw ? 0U : 1U;
    mc_dbg_554_key_stop_lvl  = stop_raw ? 0U : 1U;

    // 1. START debounce
    if (start_raw != g_start_raw_state) {
        g_start_raw_state = start_raw;
        g_start_chg_ms    = now;
    }
    bool start_trig = false;
    if (mc_time_elapsed_ms(g_start_chg_ms, MC_KEY_DEBOUNCE_MS)) {
        if (g_start_deb_state != g_start_raw_state) {
            g_start_deb_state = g_start_raw_state;
            if (!g_start_deb_state) {
                g_start_boot_held = false;
            } else if (!g_start_boot_held && (now - g_boot_ms >= MC_KEY_BOOT_IGNORE_MS)) {
                start_trig = true;
            }
        }
    }

    // 2. STOP debounce
    if (stop_raw != g_stop_raw_state) {
        g_stop_raw_state = stop_raw;
        g_stop_chg_ms    = now;
    }
    bool stop_trig = false;
    if (mc_time_elapsed_ms(g_stop_chg_ms, MC_KEY_DEBOUNCE_MS)) {
        if (g_stop_deb_state != g_stop_raw_state) {
            g_stop_deb_state = g_stop_raw_state;
            if (!g_stop_deb_state) {
                g_stop_boot_held = false;
            } else if (!g_stop_boot_held && (now - g_boot_ms >= MC_KEY_BOOT_IGNORE_MS)) {
                stop_trig = true;
            }
        }
    }

    // 3. Execute edge press effects (STOP takes priority)
    if (stop_trig) {
        g_activity_seq++;
        mc_dbg_552_key_stop_cnt++;
        (void)mc_pctl_stop(PctlFrom::Key);
    } else if (start_trig) {
        g_activity_seq++;
        mc_dbg_551_key_start_cnt++;
        (void)mc_pctl_start(PctlFrom::Key);
    }
}

}  // namespace mc
