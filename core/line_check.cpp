#include "line_check.h"
#include "hal_serial.h"

// Debug variables; visible in CubeIDE via Live Expressions.
extern "C" {
volatile uint32_t mc_dbg_chk_result = 0;   // Result of last check: 0 = ok, 1 = checksum mismatch, 2 = no checksum, 3 = checksum without line number, 4 = bad sequence
volatile int32_t  mc_dbg_chk_last_n = 0;   // Last valid line number
volatile uint32_t mc_dbg_chk_errors = 0;   // Resend request count
}

namespace mc {
namespace {

int32_t g_last_n = 0;   // Last valid line number

inline bool is_space(char c) { return (c == ' ') || (c == '\t'); }
inline bool is_digit(char c) { return (c >= '0') && (c <= '9'); }

// Does text start with M110 command? (M110 not followed by digit)
bool is_m110(const char* t) {
    const char c = t[0];
    return ((c == 'M') || (c == 'm')) && (t[1] == '1') && (t[2] == '1') && (t[3] == '0') && !is_digit(t[4]);
}

uint8_t append_text(char* dst, uint8_t pos, const char* src) {
    while ((*src != '\0') && (pos < 100U)) {
        dst[pos] = *src;
        pos = static_cast<uint8_t>(pos + 1U);
        src = src + 1;
    }
    return pos;
}

uint8_t append_uint(char* dst, uint8_t pos, uint32_t value) {
    char digits[10];
    uint8_t d = 0U;
    do {
        digits[d] = static_cast<char>('0' + (value % 10U));
        d = static_cast<uint8_t>(d + 1U);
        value /= 10U;
    } while ((value > 0U) && (d < 10U));
    while ((d > 0U) && (pos < 100U)) {
        d = static_cast<uint8_t>(d - 1U);
        dst[pos] = digits[d];
        pos = static_cast<uint8_t>(pos + 1U);
    }
    return pos;
}

// Writes signed integer (for negative line numbers like -1).
uint8_t append_int(char* dst, uint8_t pos, int32_t value) {
    if (value >= 0) { return append_uint(dst, pos, static_cast<uint32_t>(value)); }
    if (pos < 100U) {
        dst[pos] = '-';
        pos = static_cast<uint8_t>(pos + 1U);
    }
    return append_uint(dst, pos, static_cast<uint32_t>(-(value + 1)) + 1U);
}

}  // namespace

int32_t mc_line_last_number() {
    return g_last_n;
}

void mc_line_set_last_number(int32_t n) {
    g_last_n = n;
    mc_dbg_chk_last_n = g_last_n;
}

LineCheck mc_line_check(const char* line, char* out, uint16_t out_size) {
    if ((out == nullptr) || (out_size == 0U)) { return LineCheck::Ok; }
    out[0] = '\0';
    if (line == nullptr) { return LineCheck::Ok; }

    // Position of first * and end of line
    const char* star = nullptr;
    const char* end = line;
    while (*end != '\0') {
        if ((*end == '*') && (star == nullptr)) { star = end; }
        ++end;
    }
    const char* text_end = (star != nullptr) ? star : end;

    // Line number: uppercase N followed by digit, after leading spaces
    const char* p = line;
    while (is_space(*p)) { ++p; }
    bool has_n = false;
    bool neg_n = false;        // Negative N (like N-1 sent by hosts with M110)
    uint32_t n = 0U;
    const char* text = line;   // Start of command text
    if ((*p == 'N') && (is_digit(p[1]) || ((p[1] == '-') && is_digit(p[2])))) {
        has_n = true;
        ++p;
        if (*p == '-') {
            neg_n = true;
            ++p;
        }
        while (is_digit(*p)) {
            if (n <= 99999999U) { n = (n * 10U) + static_cast<uint32_t>(*p - '0'); }
            ++p;
        }
        while (is_space(*p)) { ++p; }
        text = p;
    }

    LineCheck result = LineCheck::Ok;
    if (has_n) {
        const bool m110 = is_m110(text);
        const int32_t n_signed = neg_n ? -static_cast<int32_t>(n) : static_cast<int32_t>(n);
        if ((n_signed != (g_last_n + 1)) && !m110) {
            result = LineCheck::BadSequence;
        } else if (star == nullptr) {
            result = LineCheck::NoChecksum;
        } else {
            uint8_t sum = 0U;
            for (const char* q = line; q < star; ++q) {
                sum = static_cast<uint8_t>(sum ^ static_cast<uint8_t>(*q));
            }
            const char* c = star + 1;
            bool ok = is_digit(*c);
            uint32_t value = 0U;
            while (is_digit(*c)) {
                if (value <= 9999U) { value = (value * 10U) + static_cast<uint32_t>(*c - '0'); }
                ++c;
            }
            while (is_space(*c)) { ++c; }
            if (*c != '\0') { ok = false; }   // Nothing should follow checksum number
            if (!ok || (value != sum)) { result = LineCheck::ChecksumMismatch; }
        }
        if (result == LineCheck::Ok) { g_last_n = n_signed; }
    } else if (star != nullptr) {
        result = LineCheck::NoLineNumber;
    }

    if (result == LineCheck::Ok) {
        uint16_t i = 0U;
        while ((text < text_end) && (i < static_cast<uint16_t>(out_size - 1U))) {
            out[i] = *text;
            ++i;
            ++text;
        }
        out[i] = '\0';
    }
    mc_dbg_chk_result = static_cast<uint32_t>(result);
    mc_dbg_chk_last_n = g_last_n;
    return result;
}

void mc_line_send_resend(LineCheck reason) {
    const char* what = nullptr;
    switch (reason) {
        case LineCheck::ChecksumMismatch: what = "checksum mismatch"; break;
        case LineCheck::NoChecksum:       what = "No Checksum with line number"; break;
        case LineCheck::NoLineNumber:     what = "No Line Number with checksum"; break;
        case LineCheck::BadSequence:      what = "Line Number is not Last Line Number+1"; break;
        default: return;
    }
    mc_dbg_chk_errors = mc_dbg_chk_errors + 1U;

    char buf[128];
    uint8_t n = 0U;
    n = append_text(buf, n, "Error:");
    n = append_text(buf, n, what);
    n = append_text(buf, n, ", Last Line: ");
    n = append_int(buf, n, g_last_n);
    n = append_text(buf, n, "\nResend: ");
    n = append_int(buf, n, g_last_n + 1);
    n = append_text(buf, n, "\nok\n");
    buf[n] = '\0';
    (void)mc_serial_print(buf);

    // Discard pending bytes so host restarts from requested line
    uint8_t b = 0U;
    while (mc_serial_read(b)) { }
}

}  // namespace mc
