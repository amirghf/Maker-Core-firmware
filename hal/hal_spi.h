#pragma once
// Board-independent SPI interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Board SPI buses. Currently Flash bus only.
enum class SpiBus : uint8_t {
    Spi2Flash = 0,
    Count
};

// Simultaneous transmission and reception of len bytes (max 64). Both buffers must be valid.
// CS pin control is managed by caller. true = success.
bool mc_spi_transfer(SpiBus bus, const uint8_t* tx, uint8_t* rx, uint16_t len, uint32_t timeout_ms);
// SPI auto test by reading Flash JEDEC ID (read-only, nothing written). true = healthy.
bool mc_spi_selftest();

}  // namespace mc

extern "C" {
#endif

// Bridge for C code (main.c)
int mc_spi_selftest_c(void);   // Also stores result in mc_spi_selftest_ok

#ifdef __cplusplus
}
#endif
