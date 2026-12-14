#pragma once
// Board-independent time interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Initializes timebase (hardware timer with interrupt every 100 microseconds).
// Call once after board startup.
void mc_time_init();
// Milliseconds since boot (32-bit; wraps around 0 after approx 49 days).
uint32_t mc_millis();
// Microseconds (32-bit; wraps around 0 after approx 71 minutes).
// For interval measurement, always use unsigned subtraction: mc_micros() - start
uint32_t mc_micros();
// Number of 100-microsecond ticks since timebase start.
uint32_t mc_time_ticks();
// Interrupt hook function type (step 4.3)
using TickHook = void (*)();
// Registers a very short function to be called on every 100-microsecond interrupt. Executes inside interrupt!
// nullptr = remove hook.
void mc_time_set_tick_hook(TickHook hook);
// Timebase auto test (takes approx 100 ms). true = healthy.
bool mc_time_selftest();

// Has at least interval_ms milliseconds elapsed since start_ms? (Works correctly across counter wrap)
inline bool mc_time_elapsed_ms(uint32_t start_ms, uint32_t interval_ms) {
    return (mc_millis() - start_ms) >= interval_ms;
}

}  // namespace mc

extern "C" {
#endif

// Bridges for C code (main.c)
void mc_time_init_c(void);
int  mc_time_selftest_c(void);      // Also stores result in mc_time_selftest_ok
void mc_time_tick_c(void);          // Only call from timebase timer interrupt
void mc_time_debug_poll_c(void);    // Updates debug variables

#ifdef __cplusplus
}
#endif
