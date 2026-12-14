#pragma once
// Board-independent ADC interface. No ST headers are included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Board analog channels.
enum class AdcChannel : uint8_t {
    TempExtruder = 0,
    TempBed,
    Count
};

// Reads a raw 12-bit sample (0 to 4095). true = success.
bool mc_adc_read(AdcChannel ch, uint16_t* raw12);
// ADC self-test. true = both channels returned valid samples.
bool mc_adc_selftest();
// Reads both channels once every 500 ms and updates debug variables.
void mc_adc_debug_poll();

}  // namespace mc

extern "C" {
#endif

// Bridges for C code (main.c)
int  mc_adc_selftest_c(void);      // Also stores result in mc_adc_selftest_ok
void mc_adc_debug_poll_c(void);    // For main.c main loop

#ifdef __cplusplus
}
#endif
