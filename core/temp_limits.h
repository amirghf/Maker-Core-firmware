#pragma once
// Minimum and maximum temperatures (step 4.6). No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

// Temperatures are x10 (from config/mc_config.h)
constexpr int32_t kTempExMinX10         = MC_HOTEND_MIN_TEMP_C * 10;
constexpr int32_t kTempExMaxX10         = MC_HOTEND_MAX_TEMP_C * 10;
constexpr int32_t kTempExTargetBufferX10  = MC_HOTEND_TARGET_BUFFER_C * 10;
constexpr int32_t kTempBedMinX10        = MC_BED_MIN_TEMP_C * 10;
constexpr int32_t kTempBedMaxX10        = MC_BED_MAX_TEMP_C * 10;
constexpr int32_t kTempBedTargetBufferX10 = MC_BED_TARGET_BUFFER_C * 10;

// Scheduler task (every 100 ms). Calls mc_kill if limit is exceeded.
void mc_temp_limits_poll();

}  // namespace mc
