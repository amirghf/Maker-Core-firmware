#pragma once
// Conversion of ADC average to Celsius temperature (step 4.2). Works above adc_sampler.h and hal_thermistor.h.
// Temperature is stored as "deg x10" (integer); i.e., 250 = 25.0 C.
// No ST headers are included here.
#include <stdint.h>
#include "hal_adc.h"
#include "hal_thermistor.h"

namespace mc {

enum class TempStatus : uint8_t {
    NotReady = 0,   // Valid average not ready yet
    Ok       = 1,   // Temperature calculated successfully
    Open     = 2,   // Sensor wire disconnected (ADC near max)
    Short    = 3    // Short circuit or impossible temperature (ADC near zero)
};

constexpr uint32_t kTempPeriodMs = 100;     // Conversion period
constexpr uint16_t kAdcFullX16   = 65520;   // 4095 * 16
constexpr uint16_t kAdcOpenX16   = 65280;   // Average x16 >= this value = Open (raw >= 4080)
constexpr uint16_t kAdcShortX16  = 80;      // Average x16 <= this value = Short (raw <= 5)
constexpr int32_t  kTempMinX10   = -1000;   // Minimum temperature (-100 C)
constexpr int32_t  kTempMaxX10   = 5000;    // Maximum temperature (500 C)

// Pure conversion without hardware (for easy testing).
// avg_x16: ADC average x16. Output: temp x10 and thermistor resistance in ohms (only when result is Ok).
TempStatus mc_temp_convert(const ThermistorParams& p, uint16_t avg_x16, int32_t* temp_x10, uint32_t* ohm);

// Scheduler task: converts both channels every 100ms and updates debug variables.
void mc_temp_poll();

// Last status of a channel.
TempStatus mc_temp_status(AdcChannel ch);
// Last temp x10 of a channel. Returns true and writes *temp_x10 only when status is Ok.
bool mc_temp_get_x10(AdcChannel ch, int32_t* temp_x10);

}  // namespace mc
