// MakerCore core self-tests. No ST headers included here.
#include "core_selftest.h"
#include "ring_buffer.h"
#include "scheduler.h"
#include "hal_time.h"

// Debug variables; visible in CubeIDE with Live Expressions.
extern "C" {
volatile int      mc_ring_selftest_ok    = 0;  // 1 = ring buffer self-test passed
volatile int      mc_sched_selftest_ok   = 0;  // 1 = scheduler self-test passed
volatile uint32_t mc_dbg_sched_test_fast = 0;  // Execution count of 10 ms task in test
}

namespace mc {
namespace {

bool ring_selftest() {
    RingBuffer<uint8_t, 8> rb;  // Actual capacity is 7

    // 1) Empty at start
    uint8_t v = 0;
    if (!rb.empty() || rb.size() != 0U || rb.full()) { return false; }
    if (rb.pop(v)) { return false; }
    if (rb.capacity() != 7U) { return false; }

    // 2) 7 elements fit and the 8th is refused
    for (uint8_t i = 0; i < 7U; ++i) {
        if (!rb.push(static_cast<uint8_t>(i + 10U))) { return false; }
    }
    if (!rb.full() || rb.size() != 7U) { return false; }
    if (rb.push(99U)) { return false; }

    // 3) peek shows first element without popping
    if (!rb.peek(v) || v != 10U || rb.size() != 7U) { return false; }

    // 4) FIFO order is correct
    for (uint8_t i = 0; i < 7U; ++i) {
        if (!rb.pop(v) || v != static_cast<uint8_t>(i + 10U)) { return false; }
    }
    if (!rb.empty()) { return false; }

    // 5) Index wrap: 30 iterations of write and read (larger than buffer size)
    for (uint8_t i = 0; i < 30U; ++i) {
        if (!rb.push(i)) { return false; }
        if (!rb.push(static_cast<uint8_t>(i + 100U))) { return false; }
        if (!rb.pop(v) || v != i) { return false; }
        if (!rb.pop(v) || v != static_cast<uint8_t>(i + 100U)) { return false; }
    }
    if (!rb.empty()) { return false; }

    // 6) clear empties the buffer
    (void)rb.push(1U);
    (void)rb.push(2U);
    rb.clear();
    if (!rb.empty() || rb.size() != 0U) { return false; }

    return true;
}

uint32_t g_cnt_fast  = 0;  // 10 ms task counter
uint32_t g_cnt_every = 0;  // Task counter for task executing every cycle

void task_fast()  { g_cnt_fast  = g_cnt_fast  + 1U; }
void task_every() { g_cnt_every = g_cnt_every + 1U; }
void task_dummy() {}

bool sched_selftest() {
    Scheduler s;
    g_cnt_fast  = 0;
    g_cnt_every = 0;

    // 1) Null function not accepted
    if (s.add(nullptr, 10U) != -1) { return false; }
    // 2) Task numbers start from zero and are sequential
    if (s.add(task_fast, 10U) != 0) { return false; }
    if (s.add(task_every, 0U) != 1) { return false; }
    // 3) Table fills up to capacity and then refuses
    for (uint8_t i = 2; i < Scheduler::kMaxTasks; ++i) {
        if (s.add(task_dummy, 1000U) != static_cast<int>(i)) { return false; }
    }
    if (s.add(task_dummy, 1000U) != -1) { return false; }
    if (s.count() != Scheduler::kMaxTasks) { return false; }

    // 4) Run loop for 100 ms
    const uint32_t start = mc_millis();
    while (!mc_time_elapsed_ms(start, 100U)) {
        s.run();
    }
    mc_dbg_sched_test_fast = g_cnt_fast;
    // 10 ms task should have executed approximately 10 times
    if ((g_cnt_fast < 8U) || (g_cnt_fast > 11U)) { return false; }
    // Per-cycle task should have executed much more
    if (g_cnt_every < 20U) { return false; }
    return true;
}

}  // namespace
}  // namespace mc

extern "C" int mc_ring_selftest_c(void) {
    const bool ok = mc::ring_selftest();
    mc_ring_selftest_ok = ok ? 1 : 0;
    return ok ? 1 : 0;
}

extern "C" int mc_sched_selftest_c(void) {
    const bool ok = mc::sched_selftest();
    mc_sched_selftest_ok = ok ? 1 : 0;
    return ok ? 1 : 0;
}
