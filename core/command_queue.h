#pragma once
// Command queue: parsed commands (GcodeCommand) are kept in receipt order
// so dispatcher can process them one by one later (step 3.5). Memory is static.
// No ST headers are included here.
#include <stdint.h>
#include "gcode_parser.h"

namespace mc {

constexpr uint16_t kCmdQueueSize = 8;   // Must be a power of 2. Actual capacity is 1 less (7 commands).

// Adds command (full copy) to tail of queue. Returns false = queue full and nothing added.
bool mc_cmdq_push(const GcodeCommand& cmd);
// Pops oldest command into out. Returns false = queue empty.
bool mc_cmdq_pop(GcodeCommand& out);
// Is queue full? (no space for new command)
bool mc_cmdq_full();
// Is queue empty?
bool mc_cmdq_empty();
// Clears all commands from queue.
void mc_cmdq_clear();
// Number of commands in queue.
uint16_t mc_cmdq_count();
// Actual queue capacity (7).
uint16_t mc_cmdq_capacity();

}  // namespace mc
