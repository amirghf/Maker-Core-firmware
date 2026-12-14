#pragma once
// Touch helper for UI screens (step 8.16): tap, vertical swipe, and touch beep detection.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t mc_dbg_377_uitouch_tap_cnt;    // خواندنی: تعداد ضربه‌های کامل تشخیص‌داده‌شده
extern volatile uint32_t mc_dbg_378_uitouch_tap_x;      // خواندنی: X آخرین ضربه (پیکسل)
extern volatile uint32_t mc_dbg_379_uitouch_tap_y;      // خواندنی: Y آخرین ضربه (پیکسل)
extern volatile uint32_t mc_dbg_380_uitouch_swipe_cnt;  // خواندنی: تعداد کشیدن‌های عمودی تشخیص‌داده‌شده
extern volatile uint32_t mc_dbg_381_uitouch_beep_en;    // نوشتنی: 0 = بوق لمس خاموش (پیش‌فرض 1)
extern volatile uint32_t mc_dbg_382_uitouch_beep_cnt;   // خواندنی: تعداد بوق‌های لمس
extern volatile uint32_t mc_dbg_383_uitouch_hit_id;     // خواندنی: Target of last tap. 0 = empty space, 1..5 = HOME screen buttons (START, PAUSE, STOP, RESET, MENU), 10..18 = menu items with index 0..8 (10 + index), 20 = subscreen BACK button, 30..32 = HEAT 1, HEAT 2, COOL on HOT BED screen, 40..43 = HEAT, COOL, FEED-, FEED+ on EXTRUDER screen, 44..46 = 3 FEED step chips, 47 = HOT RULE card, 48 = FAN card on EXTRUDER screen, 50..58 = -, +, HOME for 3 axes on MOVE screen (50 + item index), 60..62 = 3 STEP step chips, 63 = HOME ALL, 64 = MOTORS OFF, 70..73 = DEPLOY, STOW, TEST, ALM CLR on SENSORS screen, 80..85 = -, +, 2 setting cards on DISPLAY screen, 90 = OK button on MESSAGE screen (step 10.1)

#ifdef __cplusplus
}

namespace mc {

enum class TouchEvt : uint8_t { None = 0, Tap = 1, SwipeUp = 2, SwipeDown = 3 };

struct TouchGesture {
    TouchEvt evt;   // Event type
    uint16_t x;     // X start point (pixels)
    uint16_t y;     // Y start point (pixels)
};

// Discards old touch events and ignores taps until finger release.
// Called when opening any screen or returning to home screen.
void mc_ui_touch_reset();

// Called once per screen poll cycle during normal operation.
// Returns completed tap or vertical swipe (at most one event per poll).
TouchGesture mc_ui_touch_poll();

// Is point (px, py) inside rectangle (rx, ry, rw, rh) with margin?
bool mc_ui_touch_in_rect(uint16_t px, uint16_t py, uint16_t rx, uint16_t ry, uint16_t rw, uint16_t rh);

// Called on button tap: records hit_id and beeps if enabled.
void mc_ui_touch_accept(uint32_t hit_id);

}  // namespace mc
#endif
