#pragma once
// Board-independent SD card driver interface. No ST headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// Reads SD card detect pin with debounce. true = card inserted.
bool mc_sd_hw_card_present();

// Initial setup of SD hardware driver.
void mc_sd_hw_init();

// Reinitializes SD hardware driver (if card is present).
void mc_sd_hw_reinit();

// Non-blocking step-by-step polling and initialization task (registered in scheduler).
void mc_sd_hw_poll();

// Is SD card fully initialized and ready for read/write?
bool mc_sd_hw_ready();

// Identified card type: 0 = None, 1 = SDSC (byte address), 2 = SDHC/SDXC (sector address).
uint8_t mc_sd_hw_type();

// Total number of 512-byte sectors. Returns 0 if card is not ready.
uint32_t mc_sd_hw_sector_count();

// Reads count 512-byte sectors from sector number into buffer buf. true = success.
bool mc_sd_hw_read(uint32_t sector, uint8_t* buf, uint32_t count);

// Writes count 512-byte sectors from buffer buf into sector number. true = success.
bool mc_sd_hw_write(uint32_t sector, const uint8_t* buf, uint32_t count);

}  // namespace mc
#endif
