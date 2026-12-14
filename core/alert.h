#pragma once
// System alert and message interface (step 10.13).
// No ST headers are included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Debug variables (step 10.13)
extern volatile uint32_t mc_dbg_481_alert_force;      // Writable: 0 = no effect, 1 = Info, 2 = Warning, 3 = Error sample
extern volatile uint32_t mc_dbg_482_alert_raise_cnt;  // Read-only: Number of times mc_alert_raise was called
extern volatile uint32_t mc_dbg_483_alert_last_level; // Read-only: Last alert level: 0 = None, 1 = Info, 2 = Warning, 3 = Error
extern volatile uint32_t mc_dbg_484_alert_kill_screen;// Read-only: 1 = kill screen shown, 2 = silenced with OK
extern volatile uint32_t mc_dbg_493_alert_repeat_drop_cnt; // Read-only: Number of duplicate alerts dropped by rate limiter (step 10.13)
extern volatile uint32_t mc_dbg_496_alert_last_id;         // Read-only: AlertId of last alert (0 = None) (step 10.13)
extern volatile uint32_t mc_dbg_497_alert_id_force;        // Writable: 1 to 16 = show that alert, 0 = no effect (step 10.13)

#ifdef __cplusplus
}

namespace mc {

enum class AlertLevel : uint8_t {
    Info    = 1,
    Warning = 2,
    Error   = 3
};

// System alert IDs (step 10.13)
enum class AlertId : uint8_t {
    None                = 0,
    HomingFailed        = 1,
    ProbeFailed         = 2,
    FilChgFailed        = 3,
    FilLoadFailed       = 4,
    RunoutRefused       = 5,
    AutotuneFailed      = 6,
    SettingsSaveFailed  = 7,
    ColdExtrude         = 8,
    SplashFailed        = 9,
    SettingsEepromErr   = 10,
    SettingsInvalid     = 11,
    WatchdogReset       = 12,
    FilChgHotendOff     = 13,
    FilChgParkSkipped   = 14,
    HotendTempNeeded    = 15,
    FilamentNotFound    = 16
};

// Initialize alert module
void mc_alert_init();

// Scheduler task (polls debug test variables and ISR flags)
void mc_alert_poll();

// Raise and display system alert (buzzer + on-screen message + serial notification)
void mc_alert_raise(AlertLevel level, const char* text, const char* detail);

// Raise alert by ID with rate limiting (step 10.13)
void mc_alert_raise_id(AlertId id, const char* detail = nullptr, uint32_t code = 0U);

// Cold extrusion alert flag for polling from scheduler safely from ISR (step 10.13)
void mc_alert_cold_extrude_trigger();

}  // namespace mc
#endif
