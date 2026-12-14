#pragma once
// Board-independent display interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Preset colors in RGB565 format (16-bit)
constexpr uint16_t kColorBlack = 0x0000U;
constexpr uint16_t kColorRed   = 0xF800U;
constexpr uint16_t kColorGreen = 0x07E0U;
constexpr uint16_t kColorBlue  = 0x001FU;
constexpr uint16_t kColorWhite = 0xFFFFU;

// Initializes display (reset and init sequence). Backlight is not turned ON.
// true = all transmissions to display succeeded.
bool mc_display_init();
// Turns backlight ON or OFF.
void mc_display_backlight(bool on);
// Display dimensions in landscape mode (pixels).
uint16_t mc_display_width();
uint16_t mc_display_height();
// Fills rectangle with a color. Portion outside screen is clipped. Does nothing before mc_display_init.
void mc_display_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
// Fills entire screen with a color.
void mc_display_fill_screen(uint16_t color);
// Writes a rectangle of prepared pixels to screen. pixels must be w*h RGB565 values (row by row).
// Portion outside screen is not clipped; caller must ensure rectangle is inside screen bounds. Does nothing before mc_display_init.
void mc_display_write_pixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels);

}  // namespace mc
#endif
