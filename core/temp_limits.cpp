// Minimum and maximum temperatures (step 4.6). No ST headers included here.
#include "temp_limits.h"
#include "thermistor.h"
#include "heater_ex.h"
#include "heater_bed.h"
#include "error.h"

// Debug variables; viewed with Live Expressions in CubeIDE.
extern "C" {
volatile int32_t  mc_dbg_21_tlim_ex_min_x10  = 50;     // Extruder min x10 (display only)
volatile int32_t  mc_dbg_22_tlim_ex_max_x10  = 2750;   // Extruder max x10 (display only)
volatile int32_t  mc_dbg_23_tlim_bed_min_x10 = 50;     // Bed min x10 (display only)
volatile int32_t  mc_dbg_24_tlim_bed_max_x10 = 1300;   // Bed max x10 (display only)
volatile uint32_t mc_dbg_09_tlim_trip        = 0;      // Error code that triggered kill; 0 means not killed yet
}

namespace mc {
namespace {

constexpr uint8_t kTripPolls = 3;   // Condition must persist for this many consecutive 100 ms cycles
constexpr uint8_t kNotReadyTripPolls = 10;   // 10 consecutive 100 ms cycles, approx 1 second (step 4.10)

uint8_t g_ex_max_cnt  = 0;
uint8_t g_ex_min_cnt  = 0;
uint8_t g_ex_nr_cnt   = 0;
uint8_t g_bed_max_cnt = 0;
uint8_t g_bed_min_cnt = 0;
uint8_t g_bed_nr_cnt  = 0;

[[noreturn]] void trip(ErrorCode code) {
    mc_dbg_09_tlim_trip = static_cast<uint32_t>(code);
    mc_kill(code);
}

void check_channel(AdcChannel ch, bool demanded, int32_t min_x10, int32_t max_x10,
                   ErrorCode min_err, ErrorCode max_err,
                   uint8_t* max_cnt, uint8_t* min_cnt, uint8_t* nr_cnt) {
    int32_t t = 0;
    const bool ok = mc_temp_get_x10(ch, &t);

    // Max: Always active
    if (ok && (t >= max_x10)) {
        *max_cnt = static_cast<uint8_t>(*max_cnt + 1U);
        if (*max_cnt >= kTripPolls) { trip(max_err); }
    } else {
        *max_cnt = 0U;
    }

    // Min: Only active when heater is demanded
    bool low = false;
    if (demanded) {
        const TempStatus st = mc_temp_status(ch);
        if ((st == TempStatus::Open) || (st == TempStatus::Short)) {
            low = true;
        } else if (ok && (t < min_x10)) {
            low = true;
        }
    }
    if (low) {
        *min_cnt = static_cast<uint8_t>(*min_cnt + 1U);
        if (*min_cnt >= kTripPolls) { trip(min_err); }
    } else {
        *min_cnt = 0U;
    }

    // step 4.10: NotReady protection (ADC invalidation) when heater demanded
    // If ADC fails, sensor status becomes NotReady. Heater is off in this state, but if heater
    // is demanded, wait commands like M109 or M190 would wait indefinitely.
    // With this protection, after 10 consecutive 100 ms cycles (~1 second), board is killed with the same min temp code (MinTempExtruder / MinTempBed).
    if (demanded && (mc_temp_status(ch) == TempStatus::NotReady)) {
        *nr_cnt = static_cast<uint8_t>(*nr_cnt + 1U);
        if (*nr_cnt >= kNotReadyTripPolls) { trip(min_err); }
    } else {
        *nr_cnt = 0U;
    }
}

}  // namespace

void mc_temp_limits_poll() {
    // step 4.6: Write limits to debug variables. Necessary to prevent linker from stripping variables.
    mc_dbg_21_tlim_ex_min_x10  = kTempExMinX10;
    mc_dbg_22_tlim_ex_max_x10  = kTempExMaxX10;
    mc_dbg_23_tlim_bed_min_x10 = kTempBedMinX10;
    mc_dbg_24_tlim_bed_max_x10 = kTempBedMaxX10;

    check_channel(AdcChannel::TempExtruder, mc_heater_ex_demanded(),
                  kTempExMinX10, kTempExMaxX10,
                  ErrorCode::MinTempExtruder, ErrorCode::MaxTempExtruder,
                  &g_ex_max_cnt, &g_ex_min_cnt, &g_ex_nr_cnt);
    check_channel(AdcChannel::TempBed, mc_heater_bed_demanded(),
                  kTempBedMinX10, kTempBedMaxX10,
                  ErrorCode::MinTempBed, ErrorCode::MaxTempBed,
                  &g_bed_max_cnt, &g_bed_min_cnt, &g_bed_nr_cnt);
}

}  // namespace mc
