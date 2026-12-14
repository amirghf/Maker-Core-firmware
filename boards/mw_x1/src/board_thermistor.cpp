// Thermistor parameters for MW-X1 board (step 4.2).
// This file has no ST headers and only provides board numerical parameters.
#include "hal_thermistor.h"

namespace mc {
namespace {

// Order matches enum class AdcChannel exactly (Extruder, Bed).
// Temporary values: 4.7k pull-up (derived from multimeter thermistor measurement and ADC value),
// 100K NTC thermistor at 25C, Beta 3950 (common assumption; vendor unknown). Will be calibrated with reference thermometer in step 4.4.
constexpr ThermistorParams kParams[] = {
    { 4700.0f, 100000.0f, 25.0f, 3950.0f },   // Extruder
    { 4700.0f, 100000.0f, 25.0f, 3950.0f }    // Bed
};

}  // namespace

bool mc_thermistor_params(AdcChannel ch, ThermistorParams* out) {
    if (out == nullptr) { return false; }
    const unsigned idx = static_cast<unsigned>(ch);
    if (idx >= static_cast<unsigned>(AdcChannel::Count)) { return false; }
    *out = kParams[idx];
    return true;
}

}  // namespace mc
