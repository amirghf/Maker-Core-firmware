// Timebase for MW-X1 board based on TIM6 (1 MHz count, interrupt every 100 microseconds).
// Timer setup is in CubeMX (Prescaler=83, Period=99, timer clock 84 MHz).
// Only boards folder is allowed to include ST headers.
#include "hal_time.h"
#include "pins.h"   // Also includes stm32f4xx_hal.h
#include "tim.h"    // CubeMX generated htim6

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile int      mc_time_selftest_ok = 0;  // 1 = Time self-test passed
volatile uint32_t mc_dbg_millis = 0;
volatile uint32_t mc_dbg_micros = 0;
volatile uint32_t mc_dbg_ticks  = 0;
}

namespace mc {
namespace {

constexpr uint32_t kTickUs = 100;  // Each tick is 100 microseconds
volatile uint32_t g_ticks = 0;     // Incremented only by TIM6 interrupt
TickHook volatile g_tick_hook = nullptr;   // Interrupt hook (step 4.3)

}  // namespace

void mc_time_init() {
    g_ticks = 0;
    __HAL_TIM_SET_COUNTER(&htim6, 0);
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    HAL_TIM_Base_Start_IT(&htim6);
}

uint32_t mc_millis() {
    return HAL_GetTick();
}

uint32_t mc_time_ticks() {
    return g_ticks;
}

uint32_t mc_micros() {
    uint32_t t1;
    uint32_t t2;
    uint32_t cnt;
    uint32_t sr;
    // Order of read is important: ticks, counter, flag, ticks again. If interrupt occurs mid-read, re-read.
    do {
        t1  = g_ticks;
        cnt = TIM6->CNT;
        sr  = TIM6->SR;
        t2  = g_ticks;
    } while (t1 != t2);
    // If counter wrapped but interrupt not serviced yet (UIF flag set and small counter), add one tick
    if (((sr & TIM_SR_UIF) != 0U) && (cnt < (kTickUs / 2U))) {
        t1 = t1 + 1U;
    }
    return (t1 * kTickUs) + cnt;
}

bool mc_time_selftest() {
    // 1) mc_micros must never go backwards
    uint32_t prev = mc_micros();
    for (uint32_t i = 0; i < 2000U; ++i) {
        const uint32_t now = mc_micros();
        if (static_cast<int32_t>(now - prev) < 0) { return false; }
        prev = now;
    }

    // 2) Wait approx 100ms (with mc_millis, not HAL_Delay) and compare the three clocks
    const uint32_t ms0 = mc_millis();
    const uint32_t us0 = mc_micros();
    const uint32_t tk0 = mc_time_ticks();
    uint32_t guard = 0;
    while ((mc_millis() - ms0) < 100U) {
        // If SysTick is not working, board must not hang forever
        guard = guard + 1U;
        if (guard > 5000000U) { return false; }
    }
    const uint32_t d_ms = mc_millis() - ms0;
    const uint32_t d_us = mc_micros() - us0;
    const uint32_t d_tk = mc_time_ticks() - tk0;

    // 3) micros must match millis (mc_millis precision is ±1ms, so ±2500us tolerance)
    const int32_t err_us = static_cast<int32_t>(d_us) - static_cast<int32_t>(d_ms * 1000U);
    if ((err_us > 2500) || (err_us < -2500)) { return false; }

    // 4) Tick count must match micros (tolerance 3 ticks)
    const int32_t err_tk = static_cast<int32_t>(d_tk * kTickUs) - static_cast<int32_t>(d_us);
    if ((err_tk > 300) || (err_tk < -300)) { return false; }

    return true;
}

void mc_time_set_tick_hook(TickHook hook) {
    g_tick_hook = hook;
}

}  // namespace mc

extern "C" void mc_time_init_c(void) {
    mc::mc_time_init();
}

extern "C" int mc_time_selftest_c(void) {
    mc_time_selftest_ok = mc::mc_time_selftest() ? 1 : 0;
    return mc_time_selftest_ok;
}

extern "C" void mc_time_tick_c(void) {
    mc::g_ticks = mc::g_ticks + 1U;  // Keep very short; inside interrupt
    mc::TickHook hook = mc::g_tick_hook;
    if (hook != nullptr) {
        hook();   // step 4.3: Software PWM
    }
}

extern "C" void mc_time_debug_poll_c(void) {
    mc_dbg_millis = mc::mc_millis();
    mc_dbg_micros = mc::mc_micros();
    mc_dbg_ticks  = mc::mc_time_ticks();
}
