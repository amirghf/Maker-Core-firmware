#pragma once
// Physical START and STOP keys (step 12.10).
// No ST header is included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Physical keys debug variables (step 12.10)
extern volatile uint32_t mc_dbg_551_key_start_cnt; // Read-only: accepted START key press count
extern volatile uint32_t mc_dbg_552_key_stop_cnt;  // Read-only: accepted STOP key press count
extern volatile uint32_t mc_dbg_553_key_start_lvl; // Read-only: raw START pin level (0 = pressed)
extern volatile uint32_t mc_dbg_554_key_stop_lvl;  // Read-only: raw STOP pin level (0 = pressed)

#ifdef __cplusplus
}

namespace mc {

void mc_keys_init();
void mc_keys_poll();

uint32_t mc_keys_activity_seq();

}  // namespace mc
#endif
