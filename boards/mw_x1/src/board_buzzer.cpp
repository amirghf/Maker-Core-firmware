// Buzzer implementation for MW-X1 board (Active buzzer, HIGH active level on PC5).
// Only boards folder is allowed to include ST headers (HAL_Delay comes from pins.h).
#include "hal_buzzer.h"
#include "hal_gpio.h"
#include "pins.h"

namespace mc {
namespace {

// Turns the buzzer ON (true) or OFF (false).
inline void buzzer_set(bool on) {
    mc_gpio_write(PinId::Buzzer, on);
}

// A single beep: ms_on milliseconds ON, then ms_off milliseconds OFF.
void pulse(uint32_t ms_on, uint32_t ms_off) {
    buzzer_set(true);
    HAL_Delay(ms_on);
    buzzer_set(false);
    HAL_Delay(ms_off);
}

// Multiple consecutive beeps.
void repeat(uint8_t count, uint32_t ms_on, uint32_t ms_off) {
    for (uint8_t i = 0; i < count; ++i) {
        pulse(ms_on, ms_off);
    }
}

// Waits for key release (keys go LOW when pressed).
void wait_release(PinId key) {
    while (!mc_gpio_read(key)) {
        HAL_Delay(10);
    }
    HAL_Delay(30);  // Debounce after release
}

// Is key actually pressed? (Pressed = LOW). Wait 30ms to clear bounce.
bool key_pressed(PinId key) {
    if (mc_gpio_read(key)) { return false; }
    HAL_Delay(30);
    return !mc_gpio_read(key);
}

}  // namespace

static uint32_t g_click_off_ms = 0U;
static bool     g_click_active = false;

void mc_buzzer_click(uint32_t ms) {
    if (ms == 0U) { return; }
    const uint32_t target_off = HAL_GetTick() + ms;
    if (!g_click_active) {
        buzzer_set(true);
        g_click_active = true;
        g_click_off_ms = target_off;
    } else {
        if (target_off > g_click_off_ms) {
            g_click_off_ms = target_off;
        }
    }
}

void mc_buzzer_click_poll() {
    if (g_click_active) {
        if (HAL_GetTick() >= g_click_off_ms) {
            buzzer_set(false);
            g_click_active = false;
        }
    }
}

void mc_buzzer_off() {
    g_click_active = false;
    buzzer_set(false);
}

void mc_buzzer_beep(uint32_t ms) {
    buzzer_set(true);
    HAL_Delay(ms);
    buzzer_set(false);
}

void mc_buzzer_play(Sound sound) {
    switch (sound) {
        case Sound::Boot:    mc_buzzer_beep(200);   break;
        case Sound::Ok:      repeat(2, 100, 100);   break;
        case Sound::Warning: mc_buzzer_beep(600);   break;
        case Sound::Error:   repeat(3, 150, 150);   break;
    }
    buzzer_set(false);  // Safety: always OFF at the end
}

}  // namespace mc

static_assert(MC_SOUND_BOOT    == static_cast<int>(mc::Sound::Boot),    "MC_SOUND_BOOT does not match the enum");
static_assert(MC_SOUND_OK      == static_cast<int>(mc::Sound::Ok),      "MC_SOUND_OK does not match the enum");
static_assert(MC_SOUND_WARNING == static_cast<int>(mc::Sound::Warning), "MC_SOUND_WARNING does not match the enum");
static_assert(MC_SOUND_ERROR   == static_cast<int>(mc::Sound::Error),   "MC_SOUND_ERROR does not match the enum");

extern "C" void mc_buzzer_play_c(int sound_id) {
    if (sound_id < MC_SOUND_BOOT || sound_id > MC_SOUND_ERROR) { return; }
    mc::mc_buzzer_play(static_cast<mc::Sound>(sound_id));
}

extern "C" void mc_buzzer_test_poll_c(void) {
    using namespace mc;
    if (key_pressed(PinId::KeyStart)) {
        mc_buzzer_play(Sound::Ok);
        wait_release(PinId::KeyStart);
    } else if (key_pressed(PinId::KeyStop)) {
        mc_buzzer_play(Sound::Error);
        wait_release(PinId::KeyStop);
    } else if (key_pressed(PinId::EncBtn)) {
        mc_buzzer_play(Sound::Warning);
        wait_release(PinId::EncBtn);
    }
}
