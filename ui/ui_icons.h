#pragma once
// and‌ and tool   and and    (step 8.7).
//  with tool  gfx drawn ‌and (and image and and float).
// No ST headers included here.
#include <stdint.h>

namespace mc {

// circle filled with  (cx, cy) and radius r.  with   to ‌and.
void mc_ui_fill_circle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color);

// rectangle filled with and  radius r. to  with  .
void mc_ui_fill_rrect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t r, uint16_t color);

//  or button and‌ with border border and   fill.
void mc_ui_card(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t r, uint16_t fill, uint16_t border);

// triangle filled    with to edge function to and   int32_t.
void mc_ui_fill_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);

// and  horizontal:  filled with fill_color and  with track_color.
void mc_ui_progress(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t fill_px, uint16_t fill_color, uint16_t track_color);

// and  move andand (to 12 in 12). positive = true (triangle and to with), positive = false (triangle and to ).
void mc_icon_dir(uint16_t x, uint16_t y, bool positive, uint16_t color);

// and ‌triangle  andand and  (to 14 in 22). active: 0 =  and ‌, 1 = triangle with (positive), 2 = triangle  (negative) (step 8.7).
void mc_icon_dir_pair(uint16_t x, uint16_t y, uint8_t active, uint16_t active_color, uint16_t dim_color);

// ‌triangle vertical (to 14 in 22): mode: 0 =  and ‌, 1 = triangle with and, 2 = triangle  and, 3 =  and and.
void mc_icon_dir_pair_v(uint16_t x, uint16_t y, uint8_t mode, uint16_t top_color, uint16_t bottom_color, uint16_t dim_color);

// ‌triangle horizontal (to 22 in 14): mode: 0 =  and ‌, 1 = triangle  and, 2 = triangle left and, 3 =  and and.
void mc_icon_dir_pair_h(uint16_t x, uint16_t y, uint8_t mode, uint16_t right_color, uint16_t left_color, uint16_t dim_color);

// and‌ andcheck (24 in 24).  bg  ‌neither  and for ‌  ‌and.
void mc_icon_sd(uint16_t x, uint16_t y, uint16_t color, uint16_t bg);
void mc_icon_usb(uint16_t x, uint16_t y, uint16_t color, uint16_t bg);
void mc_icon_menu(uint16_t x, uint16_t y, uint16_t color);

// and‌ 32 in 32 and for ‌  and 
void mc_icon_nozzle(uint16_t x, uint16_t y, uint16_t accent, uint16_t body);
void mc_icon_fan(uint16_t x, uint16_t y, uint16_t accent, uint16_t body, uint16_t bg);
void mc_icon_bed(uint16_t x, uint16_t y, uint16_t accent, uint16_t body);

// and‌ button (32 in 32)
void mc_icon_play(uint16_t x, uint16_t y, uint16_t color);
void mc_icon_pause(uint16_t x, uint16_t y, uint16_t color);
void mc_icon_stop(uint16_t x, uint16_t y, uint16_t color);
void mc_icon_reset(uint16_t x, uint16_t y, uint16_t color);

// and  and in to 32 in 32 (step 8.7). id = 0 to 8.
void mc_icon_menu_item(uint16_t x, uint16_t y, uint8_t id, uint16_t color, uint16_t bg);

}  // namespace mc
