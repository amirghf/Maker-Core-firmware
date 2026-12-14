#pragma once
// Host print stop with STOP (step 13.3).
#include <stdint.h>
#include "gcode_parser.h"

extern "C" {
extern volatile uint32_t mc_dbg_566_host_active;
extern volatile uint32_t mc_dbg_567_host_latched;
extern volatile uint32_t mc_dbg_568_host_cancel_cnt;
extern volatile uint32_t mc_dbg_569_host_drop_cnt;
extern volatile uint32_t mc_dbg_570_host_release_cnt;
}

namespace mc {
void mc_host_stop_note_cmd(const GcodeCommand& cmd);
bool mc_host_stop_is_active();
void mc_host_stop_latch(uint32_t pending_ok);
bool mc_host_stop_filter(const GcodeCommand& cmd);  // true = command should not execute
void mc_host_stop_poll();
}  // namespace mc
