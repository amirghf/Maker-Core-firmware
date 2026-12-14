#pragma once
// Check line number (N) and checksum (*) like Marlin, and request resend.
// No ST header is included here.
#include <stdint.h>
#include "line_reader.h"

namespace mc {

enum class LineCheck : uint8_t {
    Ok               = 0,   // Line valid (or had no line number and checksum)
    ChecksumMismatch = 1,   // Checksum does not match line text
    NoChecksum       = 2,   // Has line number but missing checksum
    NoLineNumber     = 3,   // Has checksum but missing line number
    BadSequence      = 4    // Line number is not last line number + 1
};

// Last valid line number (starts at 0).
int32_t mc_line_last_number();

// Manually sets last valid line number (for M110 N<number> command).
void mc_line_set_last_number(int32_t n);

// Checks a full line (output of mc_line_text).
// If Ok, command text (without N and its number, without * and checksum) is written to out.
// out must have space for at least kLineMaxChars + 1 bytes. If error, out remains empty.
// Line without N and without * passes unchanged to out and counter is not updated.
// Line N with M110 command is exempt from sequence check and sets counter to its own N.
LineCheck mc_line_check(const char* line, char* out, uint16_t out_size);

// Sends error message to host: Error:<reason>, Last Line: n , Resend: n+1 , ok
// and then discards pending bytes in RX queue (like Marlin).
// Does nothing if reason is Ok.
void mc_line_send_resend(LineCheck reason);

}  // namespace mc
