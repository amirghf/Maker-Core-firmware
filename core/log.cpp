// Logging system. No ST header is included here.
#include "log.h"
#include "ring_buffer.h"
#include "hal_serial.h"
#include "../config/mc_config.h"

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile int      mc_dbg_log_level     = MC_LOG_LEVEL_DEFAULT;  // Current level: 0=Error 1=Warn 2=Info 3=Debug (can be changed via debugger)
volatile uint32_t mc_dbg_log_count     = 0;  // Count of lines pushed to queue
volatile uint32_t mc_dbg_log_dropped   = 0;  // Count of dropped lines (queue full)
volatile uint32_t mc_dbg_log_sent      = 0;  // Count of lines sent to host
volatile uint32_t mc_dbg_log_send_fail = 0;  // Count of lines failing to send
}

namespace mc {
namespace {

constexpr uint8_t kLineMax = 64;  // Max line length including \r\n and null terminator

struct LogLine {
    char text[kLineMax];
};

RingBuffer<LogLine, 16> g_lines;  // Capacity for 15 lines

char level_char(LogLevel level) {
    switch (level) {
        case LogLevel::Error: return 'E';
        case LogLevel::Warn:  return 'W';
        case LogLevel::Info:  return 'I';
        default:              return 'D';
    }
}

// Copies text from pos into dst and returns next position. Last 3 positions reserved for \r, \n, and null.
uint8_t append_text(char* dst, uint8_t pos, const char* src) {
    if (src == nullptr) { return pos; }
    while ((*src != '\0') && (pos < static_cast<uint8_t>(kLineMax - 3U))) {
        dst[pos] = *src;
        pos = static_cast<uint8_t>(pos + 1U);
        src = src + 1;
    }
    return pos;
}

void push_line(LogLevel level, const char* text, bool has_value, uint32_t value) {
    if (static_cast<int>(level) > mc_dbg_log_level) { return; }

    LogLine line = {};
    uint8_t n = 0;
    line.text[n++] = '[';
    line.text[n++] = level_char(level);
    line.text[n++] = ']';
    line.text[n++] = ' ';
    n = append_text(line.text, n, text);

    if (has_value) {
        n = append_text(line.text, n, " = ");
        char digits[10];
        uint8_t d = 0;
        do {
            digits[d++] = static_cast<char>('0' + (value % 10U));
            value = value / 10U;
        } while ((value != 0U) && (d < 10U));
        while ((d > 0U) && (n < static_cast<uint8_t>(kLineMax - 3U))) {
            d = static_cast<uint8_t>(d - 1U);
            line.text[n++] = digits[d];
        }
    }

    line.text[n++] = '\r';
    line.text[n++] = '\n';
    line.text[n]   = '\0';

    if (g_lines.push(line)) {
        mc_dbg_log_count = mc_dbg_log_count + 1U;
    } else {
        mc_dbg_log_dropped = mc_dbg_log_dropped + 1U;
    }
}

}  // namespace

void mc_log(LogLevel level, const char* text) {
    push_line(level, text, false, 0U);
}

void mc_log_value(LogLevel level, const char* text, uint32_t value) {
    push_line(level, text, true, value);
}

void mc_log_set_level(LogLevel level) {
    mc_dbg_log_level = static_cast<int>(level);
}

LogLevel mc_log_get_level() {
    return static_cast<LogLevel>(mc_dbg_log_level);
}

void mc_log_flush() {
    if (!mc_serial_connected()) { return; }
    LogLine line = {};
    if (!g_lines.pop(line)) { return; }
    if (mc_serial_print(line.text)) {
        mc_dbg_log_sent = mc_dbg_log_sent + 1U;
    } else {
        mc_dbg_log_send_fail = mc_dbg_log_send_fail + 1U;
    }
}

}  // namespace mc
