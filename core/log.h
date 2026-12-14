#pragma once
// Logging system. No ST header is included here.
// Call only from main loop tasks (not from interrupt, not from mc_kill).
#include <stdint.h>

namespace mc {

// Log level. Lower number means higher priority.
enum class LogLevel : uint8_t {
    Error = 0,
    Warn  = 1,
    Info  = 2,
    Debug = 3
};

// Pushes a log line to queue. Ignored if level is higher (lower priority) than current level.
// Text exceeding space is clipped. If queue is full, line is dropped and counted.
void mc_log(LogLevel level, const char* text);

// Same as mc_log but appends " = number" at end.
void mc_log_value(LogLevel level, const char* text, uint32_t value);

// Sets or gets current log level. Default is Info.
void mc_log_set_level(LogLevel level);
LogLevel mc_log_get_level();

// Sends one line from queue to host (only if port is open). Call as a task.
void mc_log_flush();

}  // namespace mc
