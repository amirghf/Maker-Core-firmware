#pragma once
// AT24C32D EEPROM driver (step 7.1). No ST headers are included here.
// Read and write are non-blocking: requests are registered and mc_eeprom_poll task
// processes them chunk-by-chunk (max 32 bytes) in subsequent cycles.
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint8_t  kEepromI2cAddr        = MC_EEPROM_I2C_ADDR;        // 7-bit I2C address
constexpr uint16_t kEepromSizeBytes      = MC_EEPROM_SIZE_BYTES;      // Capacity (bytes)
constexpr uint16_t kEepromPageBytes      = MC_EEPROM_PAGE_BYTES;      // Page size (bytes)
constexpr uint32_t kEepromI2cTimeoutMs   = MC_EEPROM_I2C_TIMEOUT_MS;  // I2C transfer timeout
constexpr uint32_t kEepromWriteTimeoutMs = MC_EEPROM_WRITE_TIMEOUT_MS; // Write completion timeout
constexpr uint32_t kEepromPollMs         = MC_EEPROM_POLL_PERIOD_MS;  // Task period

// Operation state
enum class EepromState : uint8_t {
    Idle  = 0,   // No operation performed
    Busy  = 1,   // Operation in progress
    Done  = 2,   // Last operation completed successfully
    Error = 3    // Last operation completed with error (code in mc_eeprom_result)
};

// Result code of last operation
constexpr uint8_t kEepromResNone     = 0;  // No operation done yet
constexpr uint8_t kEepromResOk       = 1;  // Success
constexpr uint8_t kEepromResNotFound = 2;  // Chip unresponsive
constexpr uint8_t kEepromResRefused  = 3;  // Invalid request (address/length out of bounds, zero length, null pointer)
constexpr uint8_t kEepromResWriteFail = 4; // Data send to chip failed
constexpr uint8_t kEepromResReadFail  = 5; // Read from chip failed
constexpr uint8_t kEepromResTimeout   = 6; // Chip not ready within timeout after write
constexpr uint8_t kEepromResVerify    = 7; // Verification after read mismatch (test command only)

// Called once at initialization: checks if chip responds. Does not write anything.
void mc_eeprom_init();
// Scheduler task (every kEepromPollMs): advances operation in progress and updates debug variables.
void mc_eeprom_poll();

// Did chip respond in last check?
bool mc_eeprom_present();
// Reads len bytes from address addr into buf. buf must remain valid until operation completes.
// true = request accepted (result retrieved later with mc_eeprom_state and mc_eeprom_result).
// false = refused (invalid, or previous operation still in progress).
bool mc_eeprom_read_start(uint16_t addr, uint8_t* buf, uint16_t len);
// Writes len bytes from data to address addr. data must remain valid until operation completes. Return value same as above.
bool mc_eeprom_write_start(uint16_t addr, const uint8_t* data, uint16_t len);
// State and result of last operation.
EepromState mc_eeprom_state();
uint8_t mc_eeprom_result();

}  // namespace mc
