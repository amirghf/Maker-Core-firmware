#pragma once
// Cooperative scheduler: Each task is a void function called at specified period.
// Fixed allocation, no dynamic memory. Tasks should be short and non-blocking.
#include <stdint.h>

namespace mc {

class Scheduler {
public:
    static constexpr uint8_t kMaxTasks = 64;   // step 9.2: Capacity increased from 48 to 64 because task count exceeded 48 with steps 9.2 to 9.4 (50 tasks registered)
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
