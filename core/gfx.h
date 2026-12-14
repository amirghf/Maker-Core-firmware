#pragma once
// Simple graphics tools. Only uses hal_display. No ST header is included here.
#include <stdint.h>

namespace mc {

// Construct RGB565 color from three values (0 to 255).
constexpr uint16_t mc_rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
}

// Single pixel. Out of bounds ignored.
void mc_gfx_pixel(uint16_t x, uint16_t y, uint16_t color);
// Horizontal and vertical line. Out of bounds clipped.
void mc_gfx_hline(uint16_t x, uint16_t y, uint16_t len, uint16_t color);
void mc_gfx_vline(uint16_t x, uint16_t y, uint16_t len, uint16_t color);
// Hollow rectangle with 1-pixel border thickness.
void mc_gfx_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
// Filled rectangle.
void mc_gfx_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

// Single ASCII character with scale factor (1 to 4). Character cell is 6 by 8 pixels times scale
// (last column and row are spacing). Background bg is filled. Invalid character is drawn as '?'.
void mc_gfx_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
// String drawing. '\n' moves to next line. Clipped if exceeding right edge.
void mc_gfx_text(uint16_t x, uint16_t y, const char* text, uint16_t fg, uint16_t bg, uint8_t scale);
// String width (up to first '\n' or end) in pixels.
uint16_t mc_gfx_text_width(const char* text, uint8_t scale);

}  // namespace mc
