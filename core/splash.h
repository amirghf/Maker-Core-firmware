#pragma once
// Startup splash logo display from external flash. Uses HAL only. No ST headers included here.
#include <stdint.h>

namespace mc {

constexpr uint32_t kSplashFlashAddr = 0x000000U;   // Splash logo start address in flash
constexpr uint16_t kSplashWidth     = 480U;
constexpr uint16_t kSplashHeight    = 320U;

// Reads logo from flash and displays it on screen, then turns on backlight.
// Initializes display and flash directly. Reads from flash only.
// Returns: 1 = success, 2 = display init error, 3 = flash not found,
// 4 = display size is not 480x320, 5 = flash read error.
// In cases 3, 4, and 5, MakerCore text is displayed instead of logo.
uint32_t mc_splash_show();

}  // namespace mc
