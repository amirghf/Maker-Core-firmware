#pragma once
// Board-independent STEP pulse generation timer (step 5.2). No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Allowed timer rates (pulses per second)
constexpr uint32_t kStepTimerMinHz = 1U;
constexpr uint32_t kStepTimerMaxHz = 20000U;

// Timer interrupt function type. Executes inside interrupt; must be very short.
using StepTimerFn = void (*)();

// Registers a function to be called on each timer interrupt. nullptr = remove.
void mc_steptimer_set_callback(StepTimerFn fn);
// Starts timer with rate rate_hz (between kStepTimerMinHz and kStepTimerMaxHz).
// First interrupt occurs one full period after start. Invalid rate = false and timer is not started.
bool mc_steptimer_start(uint32_t rate_hz);
// Changes rate on the fly (applies on next interrupt). Invalid rate or stopped timer = false.
bool mc_steptimer_set_rate(uint32_t rate_hz);
// Stops timer (interrupts stop). Has no effect if stopped.
void mc_steptimer_stop();
// Is timer currently running?
bool mc_steptimer_running();

}  // namespace mc

extern "C" {
#endif

// Bridge for C code (main.c). Should only be called from STEP pulse timer interrupt.
void mc_steptimer_isr_c(void);

#ifdef __cplusplus
}
#endif
