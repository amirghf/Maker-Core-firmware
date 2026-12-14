#pragma once
// Board-independent touch interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Initializes touch pins (CS output and HIGH, PEN pin input with pull-up). true = success.
bool mc_touch_init();
// Is screen currently touched? (PEN pin LOW)
bool mc_touch_pressed();
// Reads raw coordinates (0 to 4095). Returns true only if screen remained touched throughout reading.
// Returns false if not touched or SPI transmission fails, leaving x and y unchanged.
bool mc_touch_read_raw(uint16_t* x, uint16_t* y);

}  // namespace mc
#endif
