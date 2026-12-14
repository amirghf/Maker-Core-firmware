// Rotary encoder and button module (step 8.8).
// Uses hal headers only. No ST headers are included here.
#include "encoder.h"
#include "../hal/hal_gpio.h"
#include "../hal/hal_buzzer.h"
#include "../hal/hal_time.h"
#include "../config/mc_config.h"

extern "C" {
volatile int32_t  mc_dbg_313_enc_pos       = 0;  // Read-only: total rotation clicks accumulator since power-on (signed)
volatile uint32_t mc_dbg_314_enc_btn       = 0;  // Read-only: 1 = encoder button currently pressed
volatile uint32_t mc_dbg_315_enc_press_cnt = 0;  // Read-only: button press count
volatile uint32_t mc_dbg_316_enc_beep_cnt  = 0;  // Read-only: encoder-requested beep count
volatile uint32_t mc_dbg_317_enc_beep_en   = 1;  // Writable: 0 = encoder beep disabled (default 1)
}

namespace mc {
namespace {

// Previous state of 2 encoder signals (2 bits: A high, B low)
static uint8_t g_prev_ab = 0U;

// Quadrature step accumulator for click calculation
static int8_t  g_step_acc = 0;

// Accumulated rotation clicks for consumer (cleared by take_clicks)
static int32_t g_pending_clicks = 0;

// Button press flag for consumer (cleared by take_press)
static bool g_pressed_flag = false;

// Encoder activity counter (not consumed) (step 8.19)
static uint32_t g_activity_cnt = 0U;

// Button state for debouncing
static bool     g_btn_raw_state       = false;
static bool     g_btn_debounced_state = false;
static uint32_t g_btn_last_change_ms  = 0U;

// Quadrature state transition table (index = (prev_ab << 2) | curr_ab)
// 0 = no change or invalid double-transition, +1 = clockwise, -1 = counter-clockwise
static const int8_t kQuadTable[16] = {
     0,  1, -1,  0,
    -1,  0,  0,  1,
     1,  0,  0, -1,
     0, -1,  1,  0
};

}  // namespace

void mc_encoder_init() {
    // Set encoder pin modes (with pull-up)
    mc_gpio_set_mode(PinId::EncA, PinMode::InputPullUp);
    mc_gpio_set_mode(PinId::EncB, PinMode::InputPullUp);
    mc_gpio_set_mode(PinId::EncBtn, PinMode::InputPullUp);

    const bool a = mc_gpio_read(PinId::EncA);
    const bool b = mc_gpio_read(PinId::EncB);
    g_prev_ab = static_cast<uint8_t>((a ? 2U : 0U) | (b ? 1U : 0U));

    const bool btn_pressed = !mc_gpio_read(PinId::EncBtn);
    g_btn_raw_state = btn_pressed;
    g_btn_debounced_state = btn_pressed;
    g_btn_last_change_ms = mc_millis();

    g_step_acc = 0;
    g_pending_clicks = 0;
    g_pressed_flag = false;
    g_activity_cnt = 0U;

    mc_dbg_313_enc_pos = 0;
    mc_dbg_314_enc_btn = btn_pressed ? 1U : 0U;
    mc_dbg_315_enc_press_cnt = 0U;
    mc_dbg_316_enc_beep_cnt = 0U;
    mc_dbg_317_enc_beep_en = 1U;
}

void mc_encoder_poll() {
    (void)mc_dbg_317_enc_beep_en;  // Read writable variable to prevent linker optimization

    // 1. Read rotation signals A and B
    const bool a = mc_gpio_read(PinId::EncA);
    const bool b = mc_gpio_read(PinId::EncB);
    const uint8_t curr_ab = static_cast<uint8_t>((a ? 2U : 0U) | (b ? 1U : 0U));

    if (curr_ab != g_prev_ab) {
        const uint8_t index = static_cast<uint8_t>((g_prev_ab << 2U) | curr_ab);
        const int8_t step = kQuadTable[index & 0x0FU];
        g_prev_ab = curr_ab;

        if (step != 0) {
            g_step_acc = static_cast<int8_t>(g_step_acc + step);

            const int8_t steps_per_click = static_cast<int8_t>(MC_ENC_STEPS_PER_CLICK);
            if (g_step_acc >= steps_per_click) {
                g_step_acc = static_cast<int8_t>(g_step_acc - steps_per_click);
                const int32_t dir = (MC_ENC_REVERSE != 0) ? -1 : 1;
                g_pending_clicks += dir;
                g_activity_cnt = g_activity_cnt + 1U;
                mc_dbg_313_enc_pos += dir;
            } else if (g_step_acc <= -steps_per_click) {
                g_step_acc = static_cast<int8_t>(g_step_acc + steps_per_click);
                const int32_t dir = (MC_ENC_REVERSE != 0) ? 1 : -1;
                g_pending_clicks += dir;
                g_activity_cnt = g_activity_cnt + 1U;
                mc_dbg_313_enc_pos += dir;
            }
        }
    }

    // 2. Read encoder button with debouncing (pressed = LOW)
    const bool raw_pressed = !mc_gpio_read(PinId::EncBtn);
    const uint32_t now_ms = mc_millis();

    if (raw_pressed != g_btn_raw_state) {
        g_btn_raw_state = raw_pressed;
        g_btn_last_change_ms = now_ms;
    }

    if (mc_time_elapsed_ms(g_btn_last_change_ms, MC_ENC_BTN_DEBOUNCE_MS)) {
        if (g_btn_debounced_state != g_btn_raw_state) {
            g_btn_debounced_state = g_btn_raw_state;
            if (g_btn_debounced_state) {
                // Rising edge of button press
                g_pressed_flag = true;
                g_activity_cnt = g_activity_cnt + 1U;
                mc_dbg_315_enc_press_cnt = mc_dbg_315_enc_press_cnt + 1U;

                if (mc_dbg_317_enc_beep_en != 0U) {
                    mc_buzzer_click(MC_ENC_PRESS_BEEP_MS);
                    mc_dbg_316_enc_beep_cnt = mc_dbg_316_enc_beep_cnt + 1U;
                }
            }
        }
    }

    mc_dbg_314_enc_btn = g_btn_debounced_state ? 1U : 0U;

    // 3. Manage non-blocking buzzer off-time
    mc_buzzer_click_poll();
}

int32_t mc_encoder_take_clicks() {
    const int32_t val = g_pending_clicks;
    g_pending_clicks = 0;
    return val;
}

bool mc_encoder_take_press() {
    const bool val = g_pressed_flag;
    g_pressed_flag = false;
    return val;
}

bool mc_encoder_is_pressed() {
    return g_btn_debounced_state;
}

uint32_t mc_encoder_activity_count() {
    return g_activity_cnt;
}

}  // namespace mc
