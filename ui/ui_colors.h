#pragma once
// General UI common colors (step 8.7).
// No ST or HAL headers included here.
#include "../core/gfx.h"

namespace mc {

constexpr uint16_t kScreenBg     = mc_rgb565(8, 10, 16);       // ‌neither  screen
constexpr uint16_t kTopBarBg     = mc_rgb565(16, 44, 104);     // and with
constexpr uint16_t kAccentLine   = mc_rgb565(0, 200, 230);     // Line below top bar
constexpr uint16_t kCardBg       = mc_rgb565(22, 27, 38);      // ‌neither ‌ and buttons
constexpr uint16_t kCardBorder   = mc_rgb565(48, 58, 80);      // Cards border
constexpr uint16_t kBarTrack     = mc_rgb565(44, 52, 70);      // Progress bar track
constexpr uint16_t kBtnBg        = mc_rgb565(10, 30, 70);      // MENU button background
constexpr uint16_t kBtnBorder    = mc_rgb565(60, 110, 200);    // MENU button border
constexpr uint16_t kAccNozzle    = mc_rgb565(255, 120, 30);    // Extruder accent color
constexpr uint16_t kAccFan       = mc_rgb565(0, 200, 230);     // Fan accent color
constexpr uint16_t kAccBed       = mc_rgb565(240, 70, 70);     // Bed accent color
constexpr uint16_t kIconBody     = mc_rgb565(120, 135, 165);   // Icon body
constexpr uint16_t kFanBody      = mc_rgb565(46, 58, 82);      // Fan icon frame body
constexpr uint16_t kFanDisk      = mc_rgb565(10, 18, 28);      // Fan icon inner disk
constexpr uint16_t kYellowBusy   = mc_rgb565(255, 200, 0);     // Yellow busy / USB accent color
constexpr uint16_t kLabelGray    = mc_rgb565(180, 180, 180);   // labels and and 
constexpr uint16_t kDividerGray  = mc_rgb565(60, 70, 90);      // Dividers

}  // namespace mc
