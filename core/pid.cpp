// Generic PID controller (step 4.4). Hardware independent.
#include "pid.h"

namespace mc {

void Pid::reset() {
    integral_ = 0.0f;
    deriv_    = 0.0f;
    head_     = 0U;
    count_    = 0U;
    for (uint8_t i = 0U; i < kPidDerivSamples; ++i) {
        hist_[i] = 0.0f;
    }
}

float Pid::update(const PidGains& g, float target_c, float temp_c, float dt_s, PidRegion* region) {
    if (dt_s <= 0.0f) { dt_s = 0.1f; }

    // 1) Temp derivative over 1 second (to reduce noise). Until history is full, derivative is zero.
    deriv_ = 0.0f;
    if (count_ >= kPidDerivSamples) {
        deriv_ = (temp_c - hist_[head_]) / (static_cast<float>(kPidDerivSamples) * dt_s);
    }
    hist_[head_] = temp_c;
    head_ = static_cast<uint8_t>((head_ + 1U) % kPidDerivSamples);
    if (count_ < kPidDerivSamples) { count_ = static_cast<uint8_t>(count_ + 1U); }

    const float err = target_c - temp_c;

    // 2) Far below or far above target: PID does not run and integral is reset to zero.
    if (err > kPidFunctionalRangeC) {
        integral_ = 0.0f;
        if (region != nullptr) { *region = PidRegion::FullOn; }
        return kPidOutMax;
    }
    if (err < -kPidFunctionalRangeC) {
        integral_ = 0.0f;
        if (region != nullptr) { *region = PidRegion::CutOff; }
        return 0.0f;
    }
    if (region != nullptr) { *region = PidRegion::Active; }

    // 3) PID. Integral clamped between 0 and 255 and anti-windup prevents accumulation when saturated.
    const float p_term = g.kp * err;
    const float d_term = -g.kd * deriv_;   // Derivative on temperature (not error), to prevent spikes on target change

    float i_new = integral_ + g.ki * err * dt_s;
    if (i_new < 0.0f)        { i_new = 0.0f; }
    if (i_new > kPidOutMax)  { i_new = kPidOutMax; }
    const float out_pre = p_term + i_new + d_term;
    if (!((out_pre > kPidOutMax) && (err > 0.0f))) {
        integral_ = i_new;
    }

    float out = p_term + integral_ + d_term;
    if (out < 0.0f)       { out = 0.0f; }
    if (out > kPidOutMax) { out = kPidOutMax; }
    return out;
}

}  // namespace mc
