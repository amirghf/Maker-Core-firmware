#pragma once
// Host replies like Marlin: ok, error, busy, echo.
// Only uses hal_serial. No ST header is included here.
#include <stdint.h>

namespace mc {

// Set reply mode for file commands (true = file mode, ok is not sent) (step 12.3)
void mc_reply_set_file_mode(bool on);

// Sends "ok".
void mc_reply_ok();
// Sends "ok <text>\n" (like M105 reply in Marlin). Separate ok is not sent afterwards.
void mc_reply_ok_line(const char* text);
// Sends "Error:<text>" followed by "ok".
void mc_reply_error(const char* text);
// Sends "Error:Command failed: <letter><number>" followed by "ok" (when a command returns Error).
void mc_reply_command_failed(char letter, uint16_t number);
// Sends "echo:Unknown command: \"<line>\"" followed by "ok".
void mc_reply_unknown(const char* line);
// Sends "echo:busy: processing" (without ok).
void mc_reply_busy();
// Sends a line of text (with newline) to host, without ok. (Dispatcher sends ok after command completion.)
void mc_reply_line(const char* text);

}  // namespace mc
