#pragma once
// Text formatting into fixed buffers, no printf, no dynamic memory.
// dst = buffer, cap = total buffer capacity, pos = write start position. Returns next position.
// Null terminator is always appended and buffer boundaries are strictly enforced.
// No ST headers are included here.
#include <stdint.h>

namespace mc {

uint16_t mc_fmt_text(char* dst, uint16_t cap, uint16_t pos, const char* src);
uint16_t mc_fmt_uint(char* dst, uint16_t cap, uint16_t pos, uint32_t value);
// Floating point number with specified decimals (0 to 3). Example: 12.35 or -7.50
// If value rounds to zero, minus sign is omitted. Absolute value above 999999 is truncated.
// Invalid numbers (NaN) are formatted as nan.
uint16_t mc_fmt_float(char* dst, uint16_t cap, uint16_t pos, float value, uint8_t decimals);

}  // namespace mc
