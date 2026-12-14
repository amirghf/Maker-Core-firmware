#pragma once
// Board-independent GPIO interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Logical pin names. Order of this list must match kPins table in board_gpio.cpp exactly.
enum class PinId : uint8_t {
    XStep, XDir, XEn,
    YStep, YDir, YEn,
    ZStep, ZDir, ZEn,
    EStep, EDir, EEn,
    HeaterEx, HeaterBed, FanFilament,
    Buzzer, LcdBlk, LcdCs, LcdRs, LcdRes,
    TouchCs, SdCs, FlashCs, WifiCs,
    KeyStart, KeyStop, EncBtn, EncA, EncB,
    LimitXMin, LimitYMin, LimitZMin,
    FilamentSensor, SdDet, TouchIrq,
    Count  // Always last; pin count
};

enum class PinMode : uint8_t {
    Output,
    Input,          // Without internal pull-up or pull-down
    InputPullUp,
    InputPullDown
};

// Changes pin mode. When converting to output, previous level is preserved (glitch-free).
void mc_gpio_set_mode(PinId pin, PinMode mode);
// Writes only if pin is output; does nothing on input.
void mc_gpio_write(PinId pin, bool high);
// Reads physical level of pin. Invalid pin = false.
bool mc_gpio_read(PinId pin);
// Inverts output level (output pin only).
void mc_gpio_toggle(PinId pin);
// Auto test for GPIO layer. true = healthy.
bool mc_gpio_selftest();

}  // namespace mc

extern "C" {
#endif

// Bridge for C code (main.c)
int  mc_gpio_selftest_c(void);     // Also stores result in mc_gpio_selftest_ok
void mc_gpio_debug_poll_c(void);   // Updates key states in debug variables

#ifdef __cplusplus
}
#endif
