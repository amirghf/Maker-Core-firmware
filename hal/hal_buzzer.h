#pragma once
// Board-independent buzzer interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Sound codes. If numerical values change, MC_SOUND_* macros at bottom of file must be updated accordingly.
enum class Sound : uint8_t {
    Boot    = 0,  // Board booted healthily
    Ok      = 1,  // Confirmation
    Warning = 2,  // Warning
    Error   = 3   // Error
};

// Turns off buzzer immediately.
void mc_buzzer_off();
// Turns on buzzer for given duration (ms) and then turns it off (blocking).
void mc_buzzer_beep(uint32_t ms);
// Plays a complete sound code (blocking) and leaves buzzer turned off at the end.
void mc_buzzer_play(Sound sound);

// Turns on buzzer and sets non-blocking turn-off time.
void mc_buzzer_click(uint32_t ms);
// Non-blocking task: turns off buzzer if beep duration has elapsed.
void mc_buzzer_click_poll();

}  // namespace mc

extern "C" {
#endif

// Sound code numbers for C code (main.c). Must match enum class Sound.
#define MC_SOUND_BOOT    0
#define MC_SOUND_OK      1
#define MC_SOUND_WARNING 2
#define MC_SOUND_ERROR   3

// Bridge for C code. Invalid number = no action.
void mc_buzzer_play_c(int sound_id);
// On-board test: START = Ok sound, STOP = Error sound, Encoder button = Warning sound
void mc_buzzer_test_poll_c(void);

#ifdef __cplusplus
}
#endif
