#pragma once
// بازیابی و ادامه از خطاهای قابل ادامه گرمایش (بند ۱۳.۴). هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>
#include "error.h"

namespace mc {

enum class HrecState : uint8_t {
    Idle      = 0,
    Parking   = 1,
    WaitUser  = 2,
    Reheat    = 3,
    Return    = 4,
    Resetting = 5
};

void mc_hrec_init();
bool mc_hrec_try(ErrorCode code);
void mc_hrec_poll();
void mc_hrec_continue();
void mc_hrec_reset_request();
void mc_hrec_abort();
void mc_hrec_reset_count();
HrecState mc_hrec_state();
bool mc_hrec_hold_queue();
bool mc_hrec_host_waiting();

}  // namespace mc
