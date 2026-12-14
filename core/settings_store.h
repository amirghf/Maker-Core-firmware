#pragma once
// Non-volatile settings storage on EEPROM (step 7.2): Dual slots A and B with CRC32 and sequence numbers.
// No ST headers included here. Non-blocking state machine (Busy state handled across cycles).
#include <stdint.h>
#include "../config/mc_config.h"

namespace mc {

constexpr uint16_t kSettingsSlotAAddr   = MC_SETTINGS_SLOT_A_ADDR;      // Slot A address
constexpr uint16_t kSettingsSlotBAddr   = MC_SETTINGS_SLOT_B_ADDR;      // Slot B address
constexpr uint16_t kSettingsSlotBytes   = MC_SETTINGS_SLOT_BYTES;       // Slot size
constexpr uint16_t kSettingsHeaderBytes = MC_SETTINGS_HEADER_BYTES;    // Header size
constexpr uint32_t kSettingsPollMs      = MC_SETTINGS_POLL_PERIOD_MS;   // Task period
// Maximum payload data length fitting in one slot
constexpr uint16_t kSettingsPayloadMax  = static_cast<uint16_t>(MC_SETTINGS_SLOT_BYTES - MC_SETTINGS_HEADER_BYTES);

// Job state
enum class SettingsState : uint8_t {
    Idle  = 0,   // No operation performed
    Busy  = 1,   // Operation in progress
    Done  = 2,   // Last operation finished successfully
    Error = 3    // Last operation failed with error (code in mc_settings_result)
};

// Result code for last operation
constexpr uint8_t kSetResNone       = 0;  // No operation performed yet
constexpr uint8_t kSetResOk         = 1;  // Success
constexpr uint8_t kSetResEepromFail = 2;  // EEPROM did not respond, error, or step timeout
constexpr uint8_t kSetResNoValid    = 3;  // (Read only) Neither slot was valid
constexpr uint8_t kSetResVerifyFail = 4;  // Read data did not match written data after write
constexpr uint8_t kSetResRefused    = 5;  // Invalid request (null pointer, zero/excessive length, small buffer)

// Called once during startup. Performs CRC self-test only; does not touch EEPROM.
void mc_settings_init();
// Scheduler task (every kSettingsPollMs).
void mc_settings_poll();

// Save: payload (len bytes) is written to the older or corrupt slot and verified.
// payload is copied immediately and does not need to stay valid after return.
// true = request accepted; false = rejected (invalid or previous operation in progress).
bool mc_settings_save_start(const uint8_t* payload, uint16_t len);
// Restore: Data from the healthier slot (higher seq) is copied to out (up to max_len bytes).
// out must remain valid until completed. Actual length after completion is read via mc_settings_loaded_len.
bool mc_settings_load_start(uint8_t* out, uint16_t max_len);

SettingsState mc_settings_state();
uint8_t       mc_settings_result();
uint16_t      mc_settings_loaded_len();

}  // namespace mc
