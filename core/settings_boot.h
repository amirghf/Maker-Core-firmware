#pragma once
// Automatic settings boot load from EEPROM (step 7.4).
// No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint32_t kCfgBootPollMs = MC_CFG_BOOT_POLL_MS;

// Called once during startup (resets state to Idle and debug variables to zero)
void mc_cfg_boot_init();

// Scheduler task (every kCfgBootPollMs). Automatically reads settings from EEPROM and applies them.
void mc_cfg_boot_poll();

// Is boot settings loading still in progress? (true = not finished yet; false = completed)
bool mc_cfg_boot_busy();

}  // namespace mc
