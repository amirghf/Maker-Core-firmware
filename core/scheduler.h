#pragma once
// Cooperative scheduler: Each task is a void function called at specified period.
// Fixed allocation, no dynamic memory. Tasks should be short and non-blocking.
#include <stdint.h>

namespace mc {

class Scheduler {
public:
    static constexpr uint8_t kMaxTasks = 96;   // step 16: Capacity increased from 64 to 96 because 68 tasks are registered in mc_core_init_c and the last four (mc_line_poll, task_cmd_intake, mc_dispatch_poll, mc_host_stop_poll) were silently dropped.
    using TaskFn = void (*)();

    // Registers a new task. period_ms = 0 means execute every loop iteration.
    // Returns: Task ID (from 0), or -1 if function is null or capacity full.
    int add(TaskFn fn, uint32_t period_ms);
    // Should be called once per main loop iteration.
    void run();
    // Number of registered tasks.
    uint8_t count() const { return count_; }
    // Longest task execution time (microseconds) since start.
    uint32_t max_task_us() const { return max_us_; }

private:
    struct Task {
        TaskFn   fn;
        uint32_t period_ms;
        uint32_t last_ms;
    };
    Task     tasks_[kMaxTasks] = {};
    uint8_t  count_  = 0;
    uint32_t max_us_ = 0;
};

}  // namespace mc
