#pragma once
// Board-independent host communication (virtual USB) interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Has PC opened the port? (Cable connected, configured, and DTR ON)
bool mc_serial_connected();
// Number of received bytes ready for reading.
uint16_t mc_serial_available();
// Stores one received byte in out. Returns false if empty.
bool mc_serial_read(uint8_t& out);
// Transmits data to PC. Blocking (max 50ms per chunk). true = all transmitted.
bool mc_serial_write(const uint8_t* data, uint16_t len);
// Transmits a null-terminated string.
bool mc_serial_print(const char* text);
// Call every main loop iteration: startup message upon connection, and discard received data when disconnected.
void mc_serial_poll();

}  // namespace mc

extern "C" {
#endif

// Bridges for C code. First two are called from USB interrupt.
void mc_serial_rx_c(const uint8_t* data, uint32_t len);   // Received data
void mc_serial_dtr_c(int dtr);                            // DTR state (0 or 1)
void mc_serial_poll_c(void);                              // For main.c main loop

#ifdef __cplusplus
}
#endif
