#pragma once
// Thermistor parameters for each temperature channel (step 4.2). Board-independent; values provided by boards folder.
// No ST headers included here.
#include <stdint.h>
#include "hal_adc.h"

namespace mc {

// Beta model: 1/T = 1/T0 + ln(R/R0)/beta  (T in Kelvin)
struct ThermistorParams {
    float pullup_ohm;   // Pull-up resistor to 3.3V (ohms)
    float r0_ohm;       // Thermistor resistance at t0_c (ohms)
    float t0_c;         // Reference temperature (Celsius)
    float beta;         // Beta coefficient
};

// Returns parameters for a channel. false = invalid channel.
bool mc_thermistor_params(AdcChannel ch, ThermistorParams* out);

}  // namespace mc
