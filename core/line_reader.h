#pragma once
// Line reader: converts bytes received from host into full lines.
// Only uses hal_serial. No ST header is included here.
#include <stdint.h>

namespace mc {

constexpr uint16_t kLineMaxChars = 96;   // Maximum length of a line (without terminator)

// Called each main loop iteration (or short period). Reads bytes and builds complete line.
// End of line: CR, LF, or both. Empty lines are ignored.
// Control bytes (less than 0x20 and 0x7F) are ignored.
// Until a complete line is released (mc_line_release), no new byte is read.
// Lines longer than kLineMaxChars are discarded and an error is logged.
void mc_line_poll();

// Is a complete line ready to be fetched?
bool mc_line_ready();
// Ready line text (null-terminated). Valid only when mc_line_ready() is true.
const char* mc_line_text();
// Length of ready line (character count).
uint16_t mc_line_length();
// Releases ready line so next line can be read.
void mc_line_release();

}  // namespace mc
