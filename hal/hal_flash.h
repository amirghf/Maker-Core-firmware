#pragma once
// Board-independent external Flash interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

constexpr uint32_t kFlashSectorSize = 4096U;   // Smallest erasable sector size
constexpr uint32_t kFlashPageSize   = 256U;    // Write page size

// Initializes Flash and checks its ID (W25Q64 = EF 40 17). true = Flash found correctly.
bool mc_flash_init();
// Flash capacity in bytes. Returns 0 if mc_flash_init failed.
uint32_t mc_flash_capacity();
// Reads len bytes from address addr. true = success. Address out of capacity = false.
bool mc_flash_read(uint32_t addr, uint8_t* buf, uint32_t len);
// Erases a 4 KB sector (all bytes become 0xFF). addr must be multiple of 4096.
// Waits up to approx 0.4s. true = success.
bool mc_flash_erase_sector(uint32_t addr);
// Writes len bytes (automatically handles page boundaries). Target range must be previously erased. true = success.
bool mc_flash_write(uint32_t addr, const uint8_t* data, uint32_t len);

}  // namespace mc
#endif
