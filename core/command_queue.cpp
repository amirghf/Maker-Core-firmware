#include "command_queue.h"
#include "ring_buffer.h"

// Debug variables; visible in CubeIDE with Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_cq_count  = 0;   // Number of commands in queue
volatile uint32_t mc_dbg_cq_pushed = 0;   // Total commands pushed into queue
volatile uint32_t mc_dbg_cq_popped = 0;   // Total commands popped from queue
}

namespace mc {
namespace {

RingBuffer<GcodeCommand, kCmdQueueSize> g_queue;   // Static memory (approx. 1.9 KB)

}  // namespace

bool mc_cmdq_push(const GcodeCommand& cmd) {
    if (!g_queue.push(cmd)) { return false; }
    mc_dbg_cq_pushed = mc_dbg_cq_pushed + 1U;
    mc_dbg_cq_count = g_queue.size();
    return true;
}

bool mc_cmdq_pop(GcodeCommand& out) {
    if (!g_queue.pop(out)) { return false; }
    mc_dbg_cq_popped = mc_dbg_cq_popped + 1U;
    mc_dbg_cq_count = g_queue.size();
    return true;
}

bool mc_cmdq_full() {
    return g_queue.full();
}

bool mc_cmdq_empty() {
    return g_queue.empty();
}

void mc_cmdq_clear() {
    g_queue.clear();
    mc_dbg_cq_count = 0U;
}

uint16_t mc_cmdq_count() {
    return g_queue.size();
}

uint16_t mc_cmdq_capacity() {
    return g_queue.capacity();
}

}  // namespace mc
