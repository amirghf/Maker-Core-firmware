#pragma once
// Board-independent I2C interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Does a device at this 7-bit address respond on bus?
bool mc_i2c_probe(uint8_t addr7, uint32_t timeout_ms);
// Writes len bytes to device. true = success.
bool mc_i2c_write(uint8_t addr7, const uint8_t* data, uint16_t len, uint32_t timeout_ms);
// Reads len bytes from device. true = success.
bool mc_i2c_read(uint8_t addr7, uint8_t* data, uint16_t len, uint32_t timeout_ms);
// Auto test for I2C. true = healthy.
bool mc_i2c_selftest();

}  // namespace mc

extern "C" {
#endif

// Bridge for C code (main.c)
int mc_i2c_selftest_c(void);   // Also stores result in mc_i2c_selftest_ok

#ifdef __cplusplus
}
#endif
