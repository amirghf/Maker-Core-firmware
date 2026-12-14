// M9999 test command for step 3.5 (temporary; real commands come from step 3.7).
// Format: M9999 X<num> P<ms> E<0|1>
//   X is for debug variable inspection. P is Busy duration in ms.
//   E non-zero forces error return (for testing step 3.6).
//   S<num> sets X position for testing M114 (step 3.7).
// Demonstrates non-blocking execution of long-running commands (Busy).
#include "gcode_handlers.h"
#include "hal_time.h"
#include "log.h"
#include "machine_state.h"

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_m9999_runs = 0;    // Count of M9999 executions
volatile float    mc_dbg_m9999_x    = 0;    // X value of last M9999 (-999 if omitted)
}

namespace mc {

GcodeStatus mc_gcode_m9999(const GcodeCommand& cmd, bool first_call) {
    static uint32_t start_ms = 0U;
    static uint32_t wait_ms  = 0U;

    if (first_call) {
        start_ms = mc_millis();
        int32_t p = mc_gcode_int(cmd, 'P', 0);
        if (p < 0) { p = 0; }
        if (p > 10000) { p = 10000; }
        wait_ms = static_cast<uint32_t>(p);
        mc_dbg_m9999_x = mc_gcode_value(cmd, 'X', -999.0f);
        mc_log(LogLevel::Info, "M9999 start");
        if (mc_gcode_has_value(cmd, 'S')) {
            mc_position_set(kAxisX, mc_gcode_value(cmd, 'S', 0.0f));
        }
        if (mc_gcode_int(cmd, 'E', 0) != 0) {
            mc_log(LogLevel::Warn, "M9999 forced error");
            return GcodeStatus::Error;
        }
    }

    if (!mc_time_elapsed_ms(start_ms, wait_ms)) {
        return GcodeStatus::Busy;
    }

    mc_dbg_m9999_runs = mc_dbg_m9999_runs + 1U;
    mc_log(LogLevel::Info, "M9999 done");
    return GcodeStatus::Done;
}

}  // namespace mc
