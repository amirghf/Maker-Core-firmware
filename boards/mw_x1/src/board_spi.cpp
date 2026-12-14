// SPI implementation for MW-X1 board (SPI2: W25Q64 Flash and Wi-Fi on a single bus).
// Only boards folder is allowed to include ST headers.
#include "hal_spi.h"
#include "hal_gpio.h"
#include "pins.h"   // Also includes stm32f4xx_hal.h
#include "spi.h"    // CubeMX generated hspi2

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile int     mc_spi_selftest_ok = 0;  // 1 = Self-test passed
volatile uint8_t mc_dbg_flash_mfr   = 0;  // Flash manufacturer (W25Q64: should be 0xEF)
volatile uint8_t mc_dbg_flash_type  = 0;  // Flash type (W25Q64: 0x40)
volatile uint8_t mc_dbg_flash_cap   = 0;  // Flash capacity (W25Q64: 0x17)
}

namespace mc {

bool mc_spi_transfer(SpiBus bus, const uint8_t* tx, uint8_t* rx, uint16_t len, uint32_t timeout_ms) {
    if (bus != SpiBus::Spi2Flash) { return false; }
    if ((tx == nullptr) || (rx == nullptr) || (len == 0U) || (len > 64U)) { return false; }
    return HAL_SPI_TransmitReceive(&hspi2, const_cast<uint8_t*>(tx), rx, len, timeout_ms) == HAL_OK;
}

bool mc_spi_selftest() {
    // Unselect both Wi-Fi and Flash before operation (CS = HIGH).
    mc_gpio_set_mode(PinId::WifiCs, PinMode::Output);
    mc_gpio_write(PinId::WifiCs, true);
    mc_gpio_set_mode(PinId::FlashCs, PinMode::Output);
    mc_gpio_write(PinId::FlashCs, true);

    // Command 0x9F = Read JEDEC ID. 3-byte response: Manufacturer, Type, Capacity.
    const uint8_t tx[4] = { 0x9F, 0xFF, 0xFF, 0xFF };
    uint8_t rx[4] = { 0, 0, 0, 0 };

    mc_gpio_write(PinId::FlashCs, false);
    const bool ok = mc_spi_transfer(SpiBus::Spi2Flash, tx, rx, 4U, 20U);
    mc_gpio_write(PinId::FlashCs, true);

    mc_dbg_flash_mfr  = rx[1];
    mc_dbg_flash_type = rx[2];
    mc_dbg_flash_cap  = rx[3];

    const bool pass = ok && (rx[1] == 0xEF);
    mc_spi_selftest_ok = pass ? 1 : 0;
    return pass;
}

}  // namespace mc

extern "C" int mc_spi_selftest_c(void) {
    return mc::mc_spi_selftest() ? 1 : 0;
}
