#pragma once
// Parse a G-code line into command and parameters. Pure calculation, does not touch hardware.
// No ST header is included here.
#include <stdint.h>
#include "line_reader.h"

namespace mc {

constexpr uint8_t kGcodeMaxParams = 16;   // Maximum number of parameters per line

enum class GcodeResult : uint8_t {
    Ok            = 0,   // Command parsed successfully
    Empty         = 1,   // Line was empty or comment-only (not an error)
    BadCommand    = 2,   // Bad command word (does not start with G, M, or T, missing number, or number too large)
    BadParam      = 3,   // Bad parameter (invalid character, incomplete number like X- or X1.2.3)
    TooManyParams = 4    // More than kGcodeMaxParams parameters
};

struct GcodeParam {
    char  letter;      // Uppercase parameter letter, e.g. 'X'
    bool  has_value;   // false = parameter without value (like X in G28 X)
    float value;       // Value (if has_value is true)
};

// Parse result. Self-contained inside struct, remains valid after reading line from line reader
// and can be copied (e.g., inside queue).
struct GcodeCommand {
    char       letter;                     // 'G', 'M', or 'T'
    uint16_t   number;                     // e.g. 28 for G28
    int8_t     sub;                        // Digit after dot (G38.2 -> 2), and -1 if none
    uint8_t    param_count;
    uint8_t    args_offset;                // Start position of text after command word inside text
    uint8_t    source;                     // 0 = host, 1 = file (step 12.3)
    GcodeParam params[kGcodeMaxParams];
    char       text[kLineMaxChars + 1U];   // Line text without comments and trailing spaces
};

// Parses a line. line must be null-terminated.
// Rules: lowercase converted to uppercase. Comments start with ;. Spaces between params optional
// (G1X10Y20 is valid). If parameter letter appears twice, first one remains.
// For text commands (M23, M28, M30, M32, M117, M118) parameters are not parsed and only mc_gcode_args is populated.
// Line number (N) and checksum (*) are not parsed here; handled in step 3.3.
GcodeResult mc_gcode_parse(const char* line, GcodeCommand& out);

// Is parameter present in line? (with or without value)
bool mc_gcode_has(const GcodeCommand& cmd, char letter);
// Is parameter present in line with value?
bool mc_gcode_has_value(const GcodeCommand& cmd, char letter);
// Parameter value, or def if missing or value-less.
float mc_gcode_value(const GcodeCommand& cmd, char letter, float def);
// Same as above but rounded to nearest integer.
int32_t mc_gcode_int(const GcodeCommand& cmd, char letter, int32_t def);
// Text after command word (leading spaces trimmed). For M117 this is the message.
const char* mc_gcode_args(const GcodeCommand& cmd);

}  // namespace mc
