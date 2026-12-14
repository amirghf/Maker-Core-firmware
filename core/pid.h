#pragma once
// Generic PID controller (step 4.4). Hardware independent. No ST header is included here.
// Temperature in Celsius (float). Output power 0 to 255 (same scale as output_pwm).
#include <stdint.h>

namespace mc {

struct PidGains {
    float kp;   // Proportional: power per degree error
    float ki;   // Integral: power per (degree * second)
    float kd;   // Derivative: power per (degree / second)
};

enum class PidRegion : uint8_t {
    Active = 0,   // PID active
    FullOn = 1,   // Far below target: full power
    CutOff = 2    // Far above target: zero power
};

constexpr float   kPidOutMax           = 255.0f;   // Max power
constexpr float   kPidFunctionalRangeC = 15.0f;    // Outside this range from target, PID does not run (full on or zero)
constexpr uint8_t kPidDerivSamples     = 10;       // Derivative calculated over 10 previous samples (1 s)

class Pid {
public:
    // Clears internal state (integral and temp history).
    void reset();
    // Single calculation step. Output 0 to 255. region can be nullptr.
    float update(const PidGains& g, float target_c, float temp_c, float dt_s, PidRegion* region);
    // Current value of integral term (for debug)
    float integral() const { return integral_; }
    // Last temp derivative in deg/s (for debug)
    float derivative() const { return deriv_; }

private:
    float   integral_ = 0.0f;
    float   deriv_    = 0.0f;
    float   hist_[kPidDerivSamples] = {};
    uint8_t head_  = 0U;
    uint8_t count_ = 0U;
};

}  // namespace mc
