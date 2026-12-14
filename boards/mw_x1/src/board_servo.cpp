// hal_servo.h implementation with TIM1 channel 1 on pin PA8 for MW-X1 board (step 6.5).
// TIM1 in CubeMX: 1 microsecond count (Prescaler = 167) and 20 millisecond period (Period = 19999).
// Only boards folder is allowed to include ST headers.
#include "hal_servo.h"
#include "tim.h"
#include "pins.h"
#include "stm32f4xx_hal.h"

// Debug variables; visible in CubeIDE Live Expressions. Numbers are permanent.
extern "C" {
volatile uint32_t mc_dbg_232_servo_ccr      = 0;  // Readable: CCR1 value of TIM1 timer (pulse width in microseconds; 0 = no pulse)
volatile uint32_t mc_dbg_233_servo_pin_mode = 0;  // Readable: PA8 pin mode (1 = GPIO output and safe state, 2 = Timer AF and pulsing)
}

namespace mc {
namespace {

volatile bool     g_active   = false;
volatile uint32_t g_pulse_us = 0U;

// Connects servo pin to timer.
void pin_to_timer() {
    GPIO_InitTypeDef init = {};
    init.Pin       = MC_BLTOUCH_SERVO_PIN;
    init.Mode      = GPIO_MODE_AF_PP;
    init.Pull      = GPIO_NOPULL;
    init.Speed     = GPIO_SPEED_FREQ_LOW;
    init.Alternate = GPIO_AF1_TIM1;
    HAL_GPIO_Init(MC_BLTOUCH_SERVO_PORT, &init);
}

// Sets servo pin to GPIO output LOW (same safe state as board_safe_state.cpp).
void pin_to_safe_low() {
    HAL_GPIO_WritePin(MC_BLTOUCH_SERVO_PORT, MC_BLTOUCH_SERVO_PIN, GPIO_PIN_RESET);
    GPIO_InitTypeDef init = {};
    init.Pin   = MC_BLTOUCH_SERVO_PIN;
    init.Mode  = GPIO_MODE_OUTPUT_PP;
    init.Pull  = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(MC_BLTOUCH_SERVO_PORT, &init);
}

}  // namespace

bool mc_servo_start(uint32_t pulse_us) {
    if ((pulse_us < kServoMinPulseUs) || (pulse_us > kServoMaxPulseUs)) {
        return false;
    }
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse_us);
    if (!g_active) {
        pin_to_timer();
        if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK) {
            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
            pin_to_safe_low();
            return false;
        }
        g_active = true;
    }
    g_pulse_us = pulse_us;
    return true;
}

void mc_servo_stop() {
    if (!g_active) {
        return;
    }
    pin_to_safe_low();
    (void)HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
    g_active   = false;
    g_pulse_us = 0U;
}

bool mc_servo_active() {
    return g_active;
}

uint32_t mc_servo_pulse_us() {
    return g_pulse_us;
}

void mc_servo_debug_poll() {
    const unsigned index = static_cast<unsigned>(__builtin_ctz(MC_BLTOUCH_SERVO_PIN));
    mc_dbg_232_servo_ccr      = __HAL_TIM_GET_COMPARE(&htim1, TIM_CHANNEL_1);
    mc_dbg_233_servo_pin_mode = (MC_BLTOUCH_SERVO_PORT->MODER >> (index * 2U)) & 0x3U;
}

}  // namespace mc
