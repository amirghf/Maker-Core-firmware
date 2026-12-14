#pragma once
// ADC sampling and averaging (step 4.1). Works on top of hal_adc.h.
// Reads one sample from each channel every 10 ms and maintains the average of the last 16 samples.
// No ST headers are included here.
#include <stdint.h>
#include "hal_adc.h"

namespace mc {

constexpr uint8_t  kAdcWindow   = 16;   // Number of samples for averaging
constexpr uint8_t  kAdcMaxFail  = 5;    // Consecutive errors required to invalidate channel
constexpr uint32_t kAdcPeriodMs = 10;   // Interval between two samplings

// Scheduler task: Called every 10 ms and reads one sample from both channels.
void mc_adc_sampler_poll();

// Is this channel's average reliable? (16 valid samples accumulated and no 5 consecutive errors)
bool mc_adc_sampler_valid(AdcChannel ch);
// Are both channels valid?
bool mc_adc_sampler_ready();
// Average x16 (i.e. sum of 16 samples, 0 to 65520). Divided by 16 = 12-bit raw average.
// Returns false and does not modify *avg_x16 if channel is invalid.
bool mc_adc_avg_x16(AdcChannel ch, uint16_t* avg_x16);
// Milliseconds since last valid sample. 0xFFFFFFFF if no sample yet.
uint32_t mc_adc_sample_age_ms(AdcChannel ch);

}  // namespace mc
