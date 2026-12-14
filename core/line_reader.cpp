#include "line_reader.h"
#include "hal_serial.h"
#include "log.h"
#include "host_reply.h"

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_line_count    = 0;  // Count of complete lines received
volatile uint32_t mc_dbg_line_len      = 0;  // Length of last complete line
volatile uint32_t mc_dbg_line_overflow = 0;  // Count of lines exceeding limit that were discarded
}

namespace mc {
namespace {

char     g_line[kLineMaxChars + 1U];   // Line being built (null-terminated)
uint16_t g_len      = 0;               // Length of line being built
bool     g_overflow = false;           // Current line exceeded limit and must be discarded
bool     g_ready    = false;           // A full line is ready to be fetched

constexpr uint8_t kMaxBytesPerPoll = 128;   // Max bytes read per call (to keep task short)

}  // namespace

void mc_line_poll() {
    // Nobody connected: abandon partial line
    if (!mc_serial_connected()) {
        g_len = 0U;
        g_overflow = false;
        return;
    }
    // Previous line has not been fetched yet
    if (g_ready) { return; }

    uint8_t b = 0;
    for (uint8_t i = 0U; i < kMaxBytesPerPoll; ++i) {
        if (!mc_serial_read(b)) { return; }

        if ((b == '\r') || (b == '\n')) {
            // End of line
            if (g_overflow) {
                mc_dbg_line_overflow = mc_dbg_line_overflow + 1U;
                mc_log(LogLevel::Error, "line too long");
                mc_reply_error("Line too long");
                g_overflow = false;
                g_len = 0U;
                continue;
            }
            if (g_len == 0U) { continue; }   // Empty line (or second half of CRLF)
            g_line[g_len] = '\0';
            mc_dbg_line_len = g_len;
            mc_dbg_line_count = mc_dbg_line_count + 1U;
            g_ready = true;
            return;
        }

        if ((b < 0x20U) || (b == 0x7FU)) { continue; }   // Control byte: ignore

        if (g_overflow) { continue; }   // Discard until end of line
        if (g_len >= kLineMaxChars) {
            g_overflow = true;
            g_len = 0U;
            continue;
        }
        g_line[g_len] = static_cast<char>(b);
        g_len = static_cast<uint16_t>(g_len + 1U);
    }
}

bool mc_line_ready() {
    return g_ready;
}

const char* mc_line_text() {
    return g_line;
}

uint16_t mc_line_length() {
    return g_len;
}

void mc_line_release() {
    g_ready = false;
    g_len = 0U;
}

}  // namespace mc
