#pragma once
// MakerCore machine configuration (similar to Configuration.h in Marlin).
// All configurable values for the device are located here. Project must be rebuilt after any change.
// This file contains only numbers and selections and has no includes.
// Firmware version and name are in mc_version.h.

// ===================== Board and Profile Selection (step 18.1 and 18.2) =====================
// Supported board IDs (a new board receives a fresh ID with the next number).
#define MC_BOARD_ID_MW_X1     1
// Selected board for this build. Must match the CubeIDE project being built
// (each board has its own CubeIDE project in boards/<board_name>/cubemx).
#define MC_BOARD_SELECTED     MC_BOARD_ID_MW_X1

// Each board must define all macros in this profile block.
#if (MC_BOARD_SELECTED == MC_BOARD_ID_MW_X1)

// --- Kinematics (step 5.8) ---
#define MC_STEPS_PER_MM_X   40.80f
#define MC_STEPS_PER_MM_Y   393.01f
#define MC_STEPS_PER_MM_Z   399.48f
#define MC_STEPS_PER_MM_E   100.0f

#define MC_X_DIR_INVERT   0   // Invert X motor direction (0 = normal, 1 = inverted)
#define MC_Y_DIR_INVERT   1   // Invert Y motor direction (0 = normal, 1 = inverted). Step 6.3: Y switch is at front of machine
#define MC_Z_DIR_INVERT   0   // Invert Z motor direction (0 = normal, 1 = inverted)
#define MC_E_DIR_INVERT   1   // Invert extruder E motor direction (0 = normal, 1 = inverted). Step 11.3: Previous direction was inverted

// --- Software Limits (step 5.10) ---
#define MC_SOFT_MAX_X_MM    240.0f
#define MC_SOFT_MAX_Y_MM    200.0f
#define MC_SOFT_MAX_Z_MM    200.0f

// --- Homing (step 6.3 and 6.7) ---
#define MC_HOME_MAX_X_MM        260.0f
#define MC_HOME_MAX_Y_MM        210.0f
#define MC_HOME_MAX_Z_MM        210.0f
#define MC_SAFE_HOME_X_MM       100.0f
#define MC_SAFE_HOME_Y_MM       100.0f

// --- Probe (step 6.5 and 6.6) ---
// ---------------------------------------------------------------------------
// BLTouch position relative to nozzle (similar to NOZZLE_TO_PROBE_OFFSET in Marlin).
// Default values below; M851 modifies them at runtime and M500 saves them.
// Real offset on this machine: X = -30 mm, Y = +39 mm, Z = -1.95 mm.
//
//   Probe position = Nozzle position + Offset        (X and Y)
//
// Axis directions on this machine:  X+ = Left,  Y+ = Front (towards user),  Z+ = Up.
//
// Top view when standing in front of the machine:
//
//                   BACK  (Y-)
//          +------------------------------+
//          |                              |
//          |     [1]              [2]     |
//          |                              |
//   LEFT   |              N               |   RIGHT
//   (X+)   |                              |   (X-)
//          |                              |
//          |     [3]              [4]     |
//          |                              |
//          +------------------------------+
//                   FRONT (Y+)
//
//   N = Nozzle (reference point).
//   [1] X offset +, Y offset - : Probe is located to the left and behind nozzle
//   [2] X offset -, Y offset - : Probe is located to the right and behind nozzle
//   [3] X offset +, Y offset + : Probe is located to the left and in front of nozzle
//   [4] X offset -, Y offset + : Probe is located to the right and in front of nozzle   <-- This machine (-30, +39)
//
// Z offset:
//   Trigger point height of probe relative to nozzle tip.
//   Negative = Probe tip extends lower than nozzle tip (normal BLTouch state).
//   Therefore when probe triggers, nozzle is |Z offset| above bed.
//   Example: Z = -1.95 -> nozzle is 1.95 mm above bed at trigger time,
//   and firmware sets Z = +1.95 after G28.
//   Adjusted with paper method, then M851 Z.. and M500.
//
// Mesh point counts (X and Y) are defined in section 32 (MC_MESH_POINTS_X, MC_MESH_POINTS_Y).
// ---------------------------------------------------------------------------
#define MC_PROBE_OFFSET_X_MM       -30.0f
#define MC_PROBE_OFFSET_Y_MM        39.0f
#define MC_PROBE_OFFSET_Z_MM       -1.95f  // Value after paper adjustment on real machine, after nozzle length change

#define MC_PROBE_SAFE_MIN_X_MM      5.0f
#define MC_PROBE_SAFE_MAX_X_MM      185.0f
#define MC_PROBE_SAFE_MIN_Y_MM      5.0f
#define MC_PROBE_SAFE_MAX_Y_MM      185.0f

// --- Mesh (step 14.3) ---
#define MC_MESH_BED_X_MIN_MM            0.0f    // Glass edges 200x200 in "sensor position" coordinates (mm; conservative estimation)
#define MC_MESH_BED_X_MAX_MM            190.0f
#define MC_MESH_BED_Y_MIN_MM            0.0f
#define MC_MESH_BED_Y_MAX_MM            190.0f

// --- Temperature (step 4) ---
#define MC_HOTEND_MIN_TEMP_C        5
#define MC_HOTEND_MAX_TEMP_C        275
#define MC_BED_MIN_TEMP_C           5
#define MC_BED_MAX_TEMP_C           130
#define MC_HOTEND_PID_KP            20.0f
#define MC_HOTEND_PID_KI            1.0f
#define MC_HOTEND_PID_KD            100.0f

// --- Board Chips and Wiring ---
#define MC_EEPROM_I2C_ADDR          0x50    // 7-bit I2C address of AT24C32D chip (A0 to A2 tied to GND)
#define MC_EEPROM_SIZE_BYTES        4096    // Chip capacity in bytes (32 Kbit)
#define MC_EEPROM_PAGE_BYTES        32      // Write page size in bytes (a write must not cross page boundary)

#define MC_SD_DET_ACTIVE_LEVEL   0       // Pin level on PD12 when card present (0 = LOW, 1 = HIGH)
#define MC_SD_FAST_PRESCALER     8       // SPI3 high-speed prescaler (8 = approx 5.25 Mbps at 42 MHz APB1 clock)

#else
#error "MC_BOARD_SELECTED: board profile is not defined in config/mc_config.h."
#endif

// ===================== 1. Kinematics (step 5.8) =====================
// (Value defined in board profile at top of file: MC_STEPS_PER_MM_X)
// (Value defined in board profile at top of file: MC_STEPS_PER_MM_Y)
// (Value defined in board profile at top of file: MC_STEPS_PER_MM_Z)
// (Value defined in board profile at top of file: MC_STEPS_PER_MM_E)
// (Value defined in board profile at top of file: MC_X_DIR_INVERT)
// (Value defined in board profile at top of file: MC_Y_DIR_INVERT)
// (Value defined in board profile at top of file: MC_Z_DIR_INVERT)
// (Value defined in board profile at top of file: MC_E_DIR_INVERT)

// ===================== 2. Software Limits (step 5.10) =====================
// Usable travel distance after homing (mm).
#define MC_SOFT_MIN_MM      0.0f
// (Value defined in board profile at top of file: MC_SOFT_MAX_X_MM)
// (Value defined in board profile at top of file: MC_SOFT_MAX_Y_MM)
// (Value defined in board profile at top of file: MC_SOFT_MAX_Z_MM)

// ===================== 3. Speed and Acceleration (step 5.8 and 5.11) =====================
// Maximum feedrate for each axis (mm/s). Y is intentionally 5 (approx 2000 steps/s);
// can be increased after testing mechanics.
#define MC_MAX_FEED_X_MM_S      20.0f
#define MC_MAX_FEED_Y_MM_S      5.0f
#define MC_MAX_FEED_Z_MM_S      4.0f
#define MC_MAX_FEED_E_MM_S      10.0f
// Acceleration (mm/s^2)
#define MC_ACCEL_PRINT_MM_S2    100.0f
#define MC_ACCEL_RETRACT_MM_S2  100.0f
#define MC_ACCEL_TRAVEL_MM_S2   100.0f
// Minimum feedrate (M205 S) and default G1 feedrate (mm/min)
#define MC_MIN_FEED_MM_S        1.0f
#define MC_DEFAULT_FEED_MM_MIN  1500.0f
// Planner junction deviation (micrometers)
#define MC_JUNCTION_DEVIATION_UM 50U
#define MC_MOTION_ARM_AT_BOOT          1     // Initial value of mc_dbg_80_mv_arm after boot: 1 = Motion enabled (UI buttons and G-code work), 0 = Motion forbidden until 1 written in Live Expressions

// ===================== 4. Homing (step 6.3 and 6.7) =====================
// (Value defined in board profile at top of file: MC_HOME_MAX_X_MM)
// (Value defined in board profile at top of file: MC_HOME_MAX_Y_MM)
// (Value defined in board profile at top of file: MC_HOME_MAX_Z_MM)
// Fast homing speed (mm/s). Practical limit per axis is 2000 steps/s.
#define MC_HOME_FAST_X_MM_S     10.0f
#define MC_HOME_FAST_Y_MM_S     4.0f
#define MC_HOME_FAST_Z_MM_S     2.0f
// Slow homing speed and backoff speed (mm/s)
#define MC_HOME_SLOW_X_MM_S     2.0f
#define MC_HOME_SLOW_Y_MM_S     1.0f
#define MC_HOME_SLOW_Z_MM_S     0.5f
// Backoff distance between fast and slow phases (mm)
#define MC_HOME_BACKOFF_X_MM    5.0f
#define MC_HOME_BACKOFF_Y_MM    5.0f
#define MC_HOME_BACKOFF_Z_MM    3.0f
// (Value defined in board profile at top of file: MC_SAFE_HOME_X_MM)
// (Value defined in board profile at top of file: MC_SAFE_HOME_Y_MM)
// Z lift at start of G28 before moving other axes (mm and speed in mm/s) (step 6.3 and 6.7)
// When Z is unhomed, relative lift once; when Z is homed, lift to this absolute height
#define MC_HOME_Z_LIFT_MM                 20.0f
#define MC_HOME_Z_LIFT_MM_S               2.0f
#define MC_HOME_Z_LIFT_FORGET_ON_DISABLE  0     // 0 = Do not forget "lifted" state when Z driver disables. 1 = Forget (for printers where Z drops without power) (step 6.3 and 6.7)

// Z homing sensor: 1 = BLTouch, 2 = Z endstop switch.
// Currently only BLTouch is implemented and tested on device. Mode 2 is not implemented
// and cannot be tested on this board (BLTouch signal shares same Z-min input).
#define MC_Z_SENSOR_BLTOUCH     1
#define MC_Z_SENSOR_ENDSTOP     2
#define MC_Z_HOME_SENSOR        MC_Z_SENSOR_BLTOUCH
#if (MC_Z_HOME_SENSOR != MC_Z_SENSOR_BLTOUCH)
#error "MC_Z_HOME_SENSOR: only BLTouch is supported for now (value 1)."
#endif

// ===================== 5. BLTouch Probe and G30 (step 6.5 and 6.6) =====================
#define MC_PROBE_MAX_MM             10.0f   // Max downward travel distance in G30
#define MC_PROBE_APPROACH_MM_S      1.0f    // Downward approach speed until trigger
#define MC_PROBE_RETURN_MM_S        2.0f    // Return speed to starting height
// (Value defined in board profile at top of file: MC_PROBE_OFFSET_X_MM)
// (Value defined in board profile at top of file: MC_PROBE_OFFSET_Y_MM)
// (Value defined in board profile at top of file: MC_PROBE_OFFSET_Z_MM)
// Absolute value limit for offsets
#define MC_PROBE_OFFSET_XY_LIMIT_MM 50.0f
#define MC_PROBE_OFFSET_Z_LIMIT_MM  20.0f
// (Value defined in board profile at top of file: MC_PROBE_SAFE_MIN_X_MM)
// (Value defined in board profile at top of file: MC_PROBE_SAFE_MAX_X_MM)
// (Value defined in board profile at top of file: MC_PROBE_SAFE_MIN_Y_MM)
// (Value defined in board profile at top of file: MC_PROBE_SAFE_MAX_Y_MM)
// BLTouch timing (milliseconds)
#define MC_BLTOUCH_HOLD_MS          500U    // Pulse duration for each command
#define MC_BLTOUCH_SETTLE_MS        300U    // Settle delay after Deploy and Stow
#define MC_BLTOUCH_SELFTEST_MS      3000U   // Settle delay after SelfTest
#define MC_BLTOUCH_ALARM_MS         500U    // Settle delay after AlarmRelease

// ===================== 6. Endstops / Limit Switches (step 6.1) =====================
#define MC_ENDSTOP_DEBOUNCE_MS      5U      // Minimum signal stability duration

// ===================== 7. Stepper Motor Drivers =====================
// Automatic driver disable after idle duration (milliseconds). Completed later with M84 and settings.
#define MC_STEPPER_IDLE_DISABLE_MS  30000U

// ===================== 8. Temperature (step 4) =====================
// All temperatures in degrees Celsius.
// (Value defined in board profile at top of file: MC_HOTEND_MIN_TEMP_C)
// (Value defined in board profile at top of file: MC_HOTEND_MAX_TEMP_C)
#define MC_HOTEND_TARGET_BUFFER_C   15
// (Value defined in board profile at top of file: MC_BED_MIN_TEMP_C)
// (Value defined in board profile at top of file: MC_BED_MAX_TEMP_C)
#define MC_BED_TARGET_BUFFER_C      10
// Minimum extrusion temperature (M302)
#define MC_EXTRUDE_MIN_TEMP_C       170
// (Value defined in board profile at top of file: MC_HOTEND_PID_KP)
// (Value defined in board profile at top of file: MC_HOTEND_PID_KI)
// (Value defined in board profile at top of file: MC_HOTEND_PID_KD)
// Thermal protection: watch heating (period duration in seconds, required rise and hysteresis in C)
#define MC_HOTEND_WATCH_PERIOD_S    20U
#define MC_HOTEND_WATCH_RISE_C      2
#define MC_HOTEND_RUNAWAY_HYST_C    4
#define MC_HOTEND_RUNAWAY_PERIOD_S  40U
#define MC_HOTEND_FAILED_PERIOD_S   600U
#define MC_BED_WATCH_PERIOD_S       60U
#define MC_BED_WATCH_RISE_C         2
#define MC_BED_RUNAWAY_HYST_C       4
#define MC_BED_RUNAWAY_PERIOD_S     60U
#define MC_BED_FAILED_PERIOD_S      1800U
// Temperature wait (M109 and M190): window ±C, and residency duration inside window (milliseconds)
#define MC_TEMP_WAIT_WINDOW_C       1
#define MC_TEMP_WAIT_RESIDENCY_MS   10000U
// M303: Default cycle count and total timeout
#define MC_AUTOTUNE_CYCLES_DEFAULT  5
#define MC_AUTOTUNE_TIMEOUT_S       1200U

// ===================== 9. Host Communication (step 3) =====================
// Interval between echo:busy: processing messages during long commands (milliseconds)
#define MC_BUSY_REPLY_INTERVAL_MS   2000U

// ===================== 10. EEPROM Storage (step 7.1) =====================
// (Value defined in board profile at top of file: MC_EEPROM_I2C_ADDR)
// (Value defined in board profile at top of file: MC_EEPROM_SIZE_BYTES)
// (Value defined in board profile at top of file: MC_EEPROM_PAGE_BYTES)
#define MC_EEPROM_I2C_TIMEOUT_MS    20      // Max I2C transfer timeout (milliseconds)
#define MC_EEPROM_WRITE_TIMEOUT_MS  25      // Max chip wait time after write (milliseconds; actual time approx 5ms)
#define MC_EEPROM_POLL_PERIOD_MS    2       // Driver task period (milliseconds)
#define MC_EEPROM_TEST_ADDR         4032    // Start of test area (last 64 bytes of memory; only test commands write here)
#define MC_EEPROM_TEST_LEN          64      // Test area size in bytes
#define MC_EEPROM_TEST_MIS_OFFSET   20      // Misaligned write offset from start of test area (to cross page boundary)
#define MC_EEPROM_TEST_MIS_LEN      40      // Misaligned write length in bytes

// ===================== 11. Hardware Settings Storage (step 7.2) =====================
#define MC_SETTINGS_SLOT_A_ADDR          0       // Slot A start address in EEPROM (bytes)
#define MC_SETTINGS_SLOT_B_ADDR          256     // Slot B start address in EEPROM (bytes; must be after Slot A end)
#define MC_SETTINGS_SLOT_BYTES           256     // Size of each slot in bytes (header + data; test area 4032-4095 must not overlap slots)
#define MC_SETTINGS_HEADER_BYTES         16      // Size of slot header in bytes (fixed format; do not change)
#define MC_SETTINGS_MAGIC                0x4D43534EUL  // Slot magic number (letters MCSN)
#define MC_SETTINGS_FORMAT_VERSION       1       // Storage format version (increment if structure changes)
#define MC_SETTINGS_TEST_PAYLOAD_LEN     48      // Test payload length for test commands (bytes)
#define MC_SETTINGS_POLL_PERIOD_MS       5       // settings_store task period (milliseconds)
#define MC_SETTINGS_STEP_TIMEOUT_MS      500     // Max time for each step (reading or writing a slot) in milliseconds

// ===================== 12. Settings and Persistence M500 to M503 (step 7.3) =====================
#define MC_CFG_PAYLOAD_VERSION           2       // Settings payload format version (increment if layout changes)
#define MC_CFG_CMD_TIMEOUT_MS            3000    // Max timeout for M500 and M501 completion (milliseconds)
#define MC_CFG_BOOT_TIMEOUT_MS           3000    // Max timeout for auto-loading settings at boot (milliseconds); defaults remain if timeout (step 7.4)
#define MC_CFG_BOOT_POLL_MS              10      // Auto-load settings task period at boot (milliseconds) (step 7.4)

// ===================== 13. Main Screen (step 8.6 and 8.7) =====================
#define MC_UI_POLL_MS            20      // Main screen task period (milliseconds). Only one step or field is painted per cycle
#define MC_UI_SPLASH_HOLD_MS     2000    // Splash display duration before entering main screen (milliseconds)
#define MC_DEVICE_NAME           "MakerCore"   // Device name shown in main screen top bar. User changeable. Max 24 English characters (longer truncated)
#define MC_UI_TEMP_NEAR_X10      30      // Allowed diff between current and target temp for READY state, in tenths of C (30 = 3.0 C). Greater means HEAT or COOL
#define MC_UI_HOME_MSG_MS        3000    // Duration for showing button refusal reason on main screen top bar (milliseconds)
#define MC_UI_HOME_MOVE_HOLD_MS  150     // Duration after last STEP pulse of an axis to still consider it "Moving" (milliseconds)
#define MC_UI_HOME_ARROW_FLIP_MASK 0     // Invert arrow shape for each axis: bit 0 = X, 1 = Y, 2 = Z, 3 = E (1 = positive direction left or down arrow)
#define MC_UI_SCREEN_SLEEP_MS    60000   // Default idle duration before screen sleep (milliseconds) until saved from DISPLAY screen. 0 = never sleep
#define MC_UI_MENU_EXIT_MS         30000   // Default idle duration before auto exit from menu and sub-screens to main screen (milliseconds). 0 = never
#define MC_UI_DISP_MAX_S           3600    // Max allowed value for both saved times in DISPLAY screen (seconds)
#define MC_UI_DISP_SAVE_DELAY_MS   1000    // Delay after last change on DISPLAY screen before saving to EEPROM (milliseconds)

// ===================== 14. Encoder and Buzzer (step 8.8) =====================
#define MC_ENC_POLL_MS           1       // Encoder polling period (milliseconds)
#define MC_ENC_STEPS_PER_CLICK   4       // Quadrature steps per mechanical click
#define MC_ENC_REVERSE           0       // Rotation direction (0 = normal, 1 = reversed)
#define MC_ENC_BTN_DEBOUNCE_MS   20      // Encoder button debounce duration (milliseconds)
#define MC_ENC_PRESS_BEEP_MS     40      // Button press beep duration (milliseconds)

// ===================== 15. Extruder Screen (step 8.9) =====================
#define MC_UI_EX_HEAT_TEMP_C           200   // Target temp for HEAT button on Extruder screen (deg C); for button text and orange highlight activation
#define MC_UI_EX_FEED_STEP_1_MM        1     // FEED step 1 (mm)
#define MC_UI_EX_FEED_STEP_2_MM        5     // FEED step 2 (mm)
#define MC_UI_EX_FEED_STEP_3_MM        10    // FEED step 3 (mm)
#define MC_UI_EX_FEED_STEP_DEFAULT_IDX 1     // Default active step index when screen opens (0 to 2)
#define MC_UI_EX_FEED_RATE_MM_MIN      300   // FEED button move speed on Extruder screen (mm/min)
#define MC_UI_REFUSE_BEEP_MS           300   // Long beep duration for "button refused" in UI screens (milliseconds)
#define MC_UI_EX_MSG_MS                3000  // Refusal reason display duration on Extruder screen (milliseconds)
#define MC_UI_MOVE_FEED_X_MM_MIN       3000  // Move speed for X buttons on Move screen (mm/min; limited by axis max speed)
#define MC_UI_MOVE_FEED_Y_MM_MIN       600   // Move speed for Y buttons on Move screen (mm/min)
#define MC_UI_MOVE_FEED_Z_MM_MIN       150   // Move speed for Z buttons on Move screen (mm/min)
#define MC_UI_MOVE_MSG_MS              3000  // Refusal reason display duration on Move screen top bar (milliseconds)
#define MC_UI_SEN_MSG_MS               3000  // Refusal reason display duration on Sensors screen top bar (milliseconds)

// ===================== 16. Heated Bed Screen (step 8.10) =====================
#define MC_UI_BED_PRESET_1_C           100   // Target temp for first HEAT button on Bed screen (deg C; max bed target is 120)
#define MC_UI_BED_PRESET_2_C           120   // Target temp for second HEAT button on Bed screen (deg C; max bed target is 120)

// ===================== 17. Sensors Screen (step 8.12) =====================
#define MC_UI_FIL_EMPTY_LEVEL          0     // Filament sensor pin level (PA4) when filament runout occurs (1 = HIGH, 0 = LOW). Confirmed on real board: filament present = LOW, no filament = HIGH
#define MC_UI_FIL_PULL_MODE            1     // Filament sensor pin internal pull (PA4): 0 = No pull, 1 = Pull-up, 2 = Pull-down
#define MC_UI_FIL_DEBOUNCE_MS          100   // Pin level stability duration for filament state change to be accepted (milliseconds)

// ===================== 18. Touch Input and Calibration (step 8.15) =====================
#define MC_TOUCH_POLL_MS                10      // Touch polling period (milliseconds)
#define MC_TOUCH_DOWN_CONFIRM           2       // Consecutive touch cycles to confirm press
#define MC_TOUCH_UP_CONFIRM           3       // Consecutive touchless cycles to confirm release
#define MC_TOUCH_CAL_ADDR               512     // Touch calibration record address in EEPROM (bytes; separate from settings slots and test area)
#define MC_TOUCH_CAL_MAGIC              0x4C414354UL  // Record magic number (letters TCAL)
#define MC_TOUCH_CAL_FORMAT_VERSION     1       // Record format version (increment if structure changes)
#define MC_TOUCH_CAL_STORE_POLL_MS      5       // Calibration store state machine period (milliseconds)
#define MC_TOUCH_CAL_STORE_TIMEOUT_MS   500     // Max timeout for store or load operation (milliseconds)
#define MC_DISPSET_ADDR              576     // Display settings record address in EEPROM (bytes; separate from settings slots, touch record 512, and test area 4032)
#define MC_DISPSET_MAGIC             0x53505344UL  // Record magic number (letters DSPS)
#define MC_DISPSET_FORMAT_VERSION    1       // Record format version (increment if structure changes)
#define MC_DISPSET_POLL_MS           5       // Display settings state machine period (milliseconds)
#define MC_DISPSET_TIMEOUT_MS        500     // Max timeout for store or load operation (milliseconds)
#define MC_TOUCH_CAL_MIN_SPREAD         300     // Minimum raw distance between two calibration points (raw touch range 0 to 4095)
#define MC_TOUCH_CAL_RELEASE_MS         300     // Minimum pause after finger release between points (milliseconds)
#define MC_TOUCH_CAL_MAX_RETRY          3       // Max auto retry count after calculation failure
#define MC_TOUCH_TEST_MS                20000   // Test screen duration (milliseconds)
#define MC_UI_TOUCH_BEEP_MS             40      // Touch tap beep duration (milliseconds)
#define MC_UI_TOUCH_TAP_SLOP_PX         14      // Max finger displacement (pixels) to still count as a "tap"
#define MC_UI_TOUCH_SWIPE_MIN_PX        40      // Minimum vertical displacement (pixels) to count as a "swipe"
#define MC_UI_TOUCH_HIT_MARGIN_PX       4       // Extra touch hit margin around each button for easier finger tapping (pixels)

// ===================== 19. Filament Change M600 (step 9.1) =====================
#define MC_FILCHG_RETRACT_MM           2.0f   // Initial filament retract before parking (mm) — parameter E
#define MC_FILCHG_UNLOAD_MM            40.0f  // Filament unload length (mm) — parameter U
#define MC_FILCHG_LOAD_MM              40.0f  // Filament load length after change (mm) — parameter L
#define MC_FILCHG_PURGE_MM             20.0f  // Purge length after loading (mm)
#define MC_FILCHG_MAX_LEN_MM           300.0f // Max allowed E/U/L/Z in M600 command (mm)
#define MC_FILCHG_RETRACT_FEED_MM_MIN  300.0f // Initial retract and unload feedrate (mm/min)
#define MC_FILCHG_LOAD_FEED_MM_MIN     300.0f // Load feedrate (mm/min)
#define MC_FILCHG_PURGE_FEED_MM_MIN    120.0f // Purge feedrate (mm/min)
#define MC_FILCHG_PARK_X_MM            10.0f  // Park X position (mm, absolute)
#define MC_FILCHG_PARK_Y_MM            10.0f  // Park Y position (mm, absolute)
#define MC_FILCHG_Z_LIFT_MM            10.0f  // Z lift height during park (mm, relative; bounded by Z soft limit)
#define MC_FILCHG_PARK_FEED_MM_MIN     1200.0f// X/Y park and return feedrate (mm/min; limited by axis max speed)
#define MC_FILCHG_Z_FEED_MM_MIN        120.0f // Z movement feedrate (mm/min)
#define MC_FILCHG_HEAT_BAND_C          3      // Nozzle is considered "hot" when temperature is at least (target minus this value) (deg C)
#define MC_FILCHG_HEAT_TIMEOUT_S       300    // Max wait duration for nozzle heating; after which M600 ends with error (seconds)
#define MC_FILCHG_HEATER_HOLD_S        300    // Heater hold duration in user wait state; after which heater turns off and re-heats on resume (seconds, 0 = never turn off)
#define MC_FILCHG_BEEP_PERIOD_S        5      // Reminder beep interval during user wait state (seconds, 0 = no beep)
#define MC_FILCHG_BEEP_MS              150    // Each beep duration (milliseconds)
#define MC_FILCHG_KEY_DEBOUNCE_MS      50     // START button stability duration to accept press (milliseconds)

// ===================== 20. Filament Load and Unload M701 and M702 (step 9.2) =====================
#define MC_FILLOAD_LOAD_MM            40.0f  // Default load length for M701 (mm)
#define MC_FILLOAD_UNLOAD_MM          40.0f  // Default unload length for M702 (mm)
#define MC_FILLOAD_PURGE_MM           20.0f  // Purge length after M701 (mm, 0 = no purge)

// ===================== 21. Filament Runout Sensor and Auto-Pause (step 9.3 and 9.4) =====================
#define MC_FILRUN_ENABLE_DEFAULT      1      // Initial filament runout detection state after boot (1 enabled, 0 disabled)
#define MC_FILRUN_PRINT_WINDOW_S      10     // Seconds after last print move to still consider "Printing" (seconds)
#define MC_FILRUN_ALERT_BEEP_MS       500    // Filament runout alert beep duration (milliseconds)

// ===================== 22. Message Appearance Screen (step 10.1) =====================
#define MC_UI_MSG_TEXT_MAX      120   // Max character count for message main text (longer truncated)
#define MC_UI_MSG_DETAIL_MAX    56    // Max character count for message detail line
#define MC_UI_MSG_LINE_CHARS    28    // Max character count per main text line (scale 2, width 344 pixels)
#define MC_UI_MSG_MAX_LINES     3     // Max line count for main text

// ===================== 23. Endstop Check During Printing (step 10.8) =====================
#define MC_ENDSTOP_PRINT_CHECK_DEFAULT 1 // Check endstops during normal printing (1 = enabled, 0 = disabled)

// ===================== 24. System Alerts and Messages (step 10.13) =====================
#define MC_ALERT_BEEP_MS        300   // Normal system alert beep duration (milliseconds)
#define MC_ALERT_REPEAT_MS      5000U // Duplicate alerts (same ID) ignored within this interval (milliseconds) (step 10.13)
#define MC_UI_MSG_QUEUE_LEN     4U    // Message queue depth (step 10.13)

// ===================== 25. Auto Reset and Kill Safety (step 10.14) =====================
#define MC_KILL_OK_GUARD_MS        1500U  // Guard time after kill screen before OK is accepted (milliseconds)
#define MC_KILL_RESTART_DELAY_MS   600U   // Delay between OK acceptance and system reset (milliseconds)

// ===================== 26. Calibration and Motion Factors (step 11.1 and 11.3) =====================
#define MC_M301_GAIN_MAX               1000.0f  // Max value for each PID gain in M301 (step 11.1)
#define MC_SPEED_FACTOR_MIN_PCT        10U      // Minimum speed factor for M220 (percent) (step 11.3)
#define MC_SPEED_FACTOR_MAX_PCT        500U     // Maximum speed factor for M220 (percent) (step 11.3)
#define MC_SPEED_FACTOR_DEFAULT_PCT    100U     // Default speed factor for M220 (percent) (step 11.3)
#define MC_FLOW_FACTOR_MIN_PCT         10U      // Minimum flow factor for M221 (percent) (step 11.3)
#define MC_FLOW_FACTOR_MAX_PCT         200U     // Maximum flow factor for M221 (percent) (step 11.3)
#define MC_FLOW_FACTOR_DEFAULT_PCT     100U     // Default flow factor for M221 (percent) (step 11.3)
#define MC_M117_TEXT_MAX               40U      // Max text length for M117 in characters (step 11.3)
#define MC_M300_DEFAULT_MS             200U     // Default beep duration for M300 (milliseconds) (step 11.3)
#define MC_M300_MAX_MS                 1000U    // Max beep duration for M300 (milliseconds) (step 11.3)

// ===================== 27. SD Card on SPI3 (step 12.1) =====================
// (Value defined in board profile at top of file: MC_SD_DET_ACTIVE_LEVEL)
#define MC_SD_DET_DEBOUNCE_MS    200     // Pin level stability duration for card insertion/removal detection (milliseconds)
#define MC_SD_POLL_MS            10      // SD card polling and init task period (milliseconds)
#define MC_SD_INIT_TIMEOUT_MS    1000    // Max SD card init timeout (milliseconds)
#define MC_SD_READ_TIMEOUT_MS    200     // Max SD sector read timeout (milliseconds)
#define MC_SD_WRITE_TIMEOUT_MS   500     // Max SD sector write timeout (milliseconds)
// (Value defined in board profile at top of file: MC_SD_FAST_PRESCALER)
#define MC_SD_MOUNT_RETRY_MS     1000    // Interval between auto-mount retries after failure (milliseconds) (step 12.2)
#define MC_SD_MOUNT_MAX_RETRY    3       // Max auto-mount retry count after card insertion (step 12.2)
#define MC_USB_MOUNT_RETRY_MS    1000    // Interval between USB flash auto-mount retries (milliseconds) (step 12.4)
#define MC_USB_MOUNT_MAX_RETRY   3       // Max USB flash auto-mount retry count (step 12.4)

// ===================== 28. File Execution and SD Printing (step 12.3 and 12.6) =====================
#define MC_SDPRINT_POLL_MS           10     // File printing task period (milliseconds)
#define MC_SDPRINT_QUEUE_RESERVE     2      // Queue reserve slots not filled by file printing
#define MC_SDPRINT_M27_MAX_S         60     // Max auto-report interval for M27 (seconds)
#define MC_SDPRINT_ETA_MIN_PCT       2      // Minimum progress percent before remaining time is estimated (percent)

// ===================== 29. File Selection and Print Control (step 12.8, 12.9, 12.10, 12.12, 15.7) =====================
#define MC_FSEL_EXT_1                "GCO"  // Selectable file extension 1
#define MC_FSEL_EXT_2                "GCODE"// Selectable file extension 2
#define MC_FSEL_EXT_3                "G"    // Selectable file extension 3
#define MC_FSEL_MAX_SCAN             200    // Max entries checked per folder traversal
#define MC_FSEL_NAME_MAX             40     // File name buffer size including NUL
#define MC_UI_SRC_HOST_TEXT          "USART"// Input source text when input is from PC
#define MC_UI_FNAME_TITLE_MAX        28     // Max file name characters in main screen top bar
#define MC_KEY_POLL_MS               10     // Physical START and STOP key task period (milliseconds)
#define MC_KEY_DEBOUNCE_MS           30     // Key level stability duration to accept press (milliseconds)
#define MC_KEY_BOOT_IGNORE_MS        1000   // Duration after boot where key presses are ignored (milliseconds)
#define MC_UI_BLOCK_JOG_WHILE_PRINT  1      // 1 = Manual jog buttons in UI are refused while file print is active
#define MC_UI_SD_ENC_REVERSE         0      // SD file list: 1 = reverse encoder rotation direction on this page (0 = normal) (step 15.7)
#define MC_UI_OTG_ENC_REVERSE        0      // USB OTG file list: 1 = reverse encoder rotation direction on this page (0 = normal) (step 15.7)
#define MC_FSEL_RESCAN_MS            500    // File selection screen periodic folder rescan interval (milliseconds) (step 15.7)

// ===================== 30. Checks and Messages Switches (step 13.2) =====================
// 1 = Enabled, 0 = Disabled. Min/Max temp and M112 have no switches and are always active.
// Warning: Disabling thermal protections creates a fire risk.
#define MC_CHECK_THERMAL_RUNAWAY   1
#define MC_CHECK_WATCH_HEATING     1
#define MC_CHECK_HEATER_FAILED     1
#define MC_CHECK_COLD_EXTRUDE      1
#define MC_CHECK_SOFT_LIMITS       1
// Endstop check during printing: MC_ENDSTOP_PRINT_CHECK_DEFAULT (section 23)
// Filament runout sensor: MC_FILRUN_ENABLE_DEFAULT (section 21)
#define MC_MSG_ERROR_ENABLE        1   // Error message on display and beep
#define MC_MSG_WARNING_ENABLE      1   // Warning message
#define MC_MSG_INFO_ENABLE         1   // Info message
#if (MC_CHECK_THERMAL_RUNAWAY == 0) || (MC_CHECK_WATCH_HEATING == 0) || (MC_CHECK_HEATER_FAILED == 0)
#warning "MakerCore: a heater protection is DISABLED (fire risk)"
#endif
#define MC_HOST_ACTIVE_WINDOW_S    30  // Seconds after last move or heating during which PC print is active
#define MC_HOST_STOP_SEND_ERROR    0   // 1 = Send Error line in addition to action:cancel

// ===================== 31. Heating Error Control and Pre-Print Settings (step 13.4 and 13.5) =====================
#define MC_HEAT_CONTINUE_ENABLE         1   // 1 = Enable CONTINUE button for recoverable heating errors
#define MC_HEAT_CONTINUE_MAX            2   // Max allowed continue attempts
#define MC_HEAT_CONTINUE_BEEP_PERIOD_S  10  // Reminder beep interval during user wait (seconds)
#define MC_HEAT_CONTINUE_RESET_DELAY_MS 500 // Delay before system reset (milliseconds)
#define MC_HREC_UI_TEMP_MS              500 // Min interval between HEATING ERROR screen temp updates (milliseconds)

#define MC_PREPRINT_CHECK_ENABLE        1   // 1 = Enable initial check and setup before SD/OTG print
#define MC_PREPRINT_AUTO_HOME           1   // 1 = Automatically execute G28 before printing if unhomed

// ===================== 32. Advanced Features (step 14.1 to 14.5) =====================
// 14.1 Linear Advance
#define MC_LA_K_DEFAULT                 0.0f    // Seconds; default K value (disabled)
#define MC_LA_K_MAX                     2.0f    // Seconds; max allowed K
#define MC_LA_MAX_EXTRA_STEPS           400U    // E steps; extra cap per phase per block

// 14.2 S-curve
#define MC_SCURVE_DEFAULT               0       // 0 disabled, 1 enabled; default
#define MC_SCURVE_ACCEL_SCALE           0.5f    // Effective acceleration scale factor when S-curve is enabled
#define MC_SCURVE_MIN_STEPS             16U     // Steps; below this, standard trapezoidal block is executed

// 14.3 Bed Leveling (Mesh)

// Mesh point count: MC_MESH_POINTS_X points along X, MC_MESH_POINTS_Y points along Y (each 2..5).
// Total points = X * Y (now 2 x 3 = 6), evenly spaced over the "probe area".
// Probe area = the overlap of:
//   (1) the bed glass edges (MC_MESH_BED_X/Y_MIN/MAX) minus MC_MESH_MARGIN_MM,
//       in PROBE-position coordinates,
//   (2) the nozzle soft limits (minus MC_MESH_NOZZLE_EDGE_MM) shifted by the probe offset.
// G29 refuses to run if the area is narrower than MC_MESH_MIN_SPAN_MM in X or in Y.
//
// Example 2 x 3 (o = one probe point), top view as seen from the front of the machine:
//
//                     BACK  (Y low)
//
//     LEFT (X high)   o         o   RIGHT (X low)
//                     o         o
//                     o         o
//
//                     FRONT (Y concept)
//
// After changing the point count, run G29 again and save with M500.

#define MC_MESH_POINTS_X                2       // Mesh point count X (2 to 5)
#define MC_MESH_POINTS_Y                3       // Mesh point count Y (2 to 5)
// (Value defined in board profile at top of file: MC_MESH_BED_X_MIN_MM)
// (Value defined in board profile at top of file: MC_MESH_BED_X_MAX_MM)
// (Value defined in board profile at top of file: MC_MESH_BED_Y_MIN_MM)
// (Value defined in board profile at top of file: MC_MESH_BED_Y_MAX_MM)
#define MC_MESH_MARGIN_MM               15.0f   // Sensor margin from glass edge (mm)
#define MC_MESH_NOZZLE_EDGE_MM          2.0f    // Nozzle never approaches closer than this to soft limits (mm)
#define MC_MESH_MIN_SPAN_MM             20.0f   // Minimum point area span per axis (mm)
#define MC_MESH_PROBE_MIN_Z_MM          0.5f    // In G29 nozzle never goes below this height (mm)
#define MC_MESH_Z_CLEARANCE_MM          5.0f    // Z height for moving between points and ending G29 (mm)
#define MC_MESH_SEG_MM                  5.0f    // Max length of each XY segment with active compensation (mm)
#define MC_MESH_REENABLE_AFTER_G28      0       // 1 = Auto re-enable mesh after G28
#define MC_ZCOMP_MAX_MM                 1.5f    // Max absolute Z compensation (mm)
#define MC_ZCOMP_MIN_PHYS_Z_MM          0.0f    // Lowest allowed physical Z (mm)

// 14.4 Input shaping
#define MC_SHAPER_QUEUE_SIZE            64U     // Power of 2; delayed pulse buffer depth
#define MC_SHAPER_TAIL_HZ               1000U   // Timer rate during buffer flush after last block (Hz)
#define MC_SHAPER_ZETA_DEFAULT          0.10f   // Default damping ratio
#define MC_SHAPER_F_MIN_HZ              5.0f    // Minimum allowed frequency (Hz)
#define MC_SHAPER_F_MAX_HZ              200.0f  // Maximum allowed frequency (Hz)

// 14.5 Babystepping and Live Z Offset
#define MC_BABY_MAX_TOTAL_MM            1.0f    // Max absolute baby value (mm)
#define MC_BABY_MAX_STEPS_PER_MOVE      40U     // Z steps; max baby cap in one move
#define MC_BABY_IDLE_FEED_MM_MIN        60.0f   // Idle Z move feedrate (mm/min)
#define MC_BABY_RESET_ON_HOME           0       // 1 = Reset baby after G28
#define MC_BABY_RESET_ON_PRINT_START    1       // 1 = Reset baby at print start
#define MC_UI_BABY_STEP_MM              0.02f   // Baby step change per UI Move screen Z button tap (mm)

// ===================== 32A. Mechanism and Kinematics (step 15.1 and 15.2) =====================
#define MC_KIN_CARTESIAN   0   // Mechanism id: Cartesian (motor A, B, C move X, Y, Z directly)
#define MC_KIN_COREXY      1   // Mechanism id: CoreXY
#define MC_KIN_COREXZ      2   // Mechanism id: CoreXZ
#define MC_KIN_COREYZ      3   // Mechanism id: CoreYZ
#define MC_KIN_DELTA       4   // Mechanism id: Delta
#define MC_KIN_SCARA       5   // Mechanism id: SCARA
#define MC_KIN_POLAR       6   // Mechanism id: Polar
#define MC_KIN_COREXY_INV  7   // Mechanism id: CoreXY inverted (roles of motor A and B swapped)
#define MC_KIN_COREXZ_INV  8   // Mechanism id: CoreXZ inverted (roles of motor A and C swapped)
#define MC_KIN_COREYZ_INV  9   // Mechanism id: CoreYZ inverted (roles of motor B and C swapped)
// ===================== 15.7-B Homing of non-Cartesian mechanisms =====================
#define MC_ENABLE_REAL_NONCARTESIAN 0      // 0 = real machine must be Cartesian (safe default). 1 = allow MC_KINEMATICS other than Cartesian on the real machine.
#define MC_DELTA_HOME_DIR           1      // Delta: direction a carriage moves toward its top switch in motor space (1 = up/positive, -1 = negative)
#define MC_DELTA_HOME_MAX_MM        350.0f // Delta: max carriage travel searched for a switch before "endstop not found" (mm)
#define MC_DELTA_HOME_BACKOFF_MM    5.0f   // Delta: back-off distance after the fast hit (mm)
#define MC_SCARA_HOME_A_DEG         45.9f  // SCARA: shoulder angle when its switch is pressed (deg). PLACEHOLDER: set from the real machine
#define MC_SCARA_HOME_B_DEG         112.0f // SCARA: elbow angle (relative to arm 1) when its switch is pressed (deg). PLACEHOLDER
#define MC_SCARA_HOME_DIR_A         -1     // SCARA: direction the shoulder moves toward its switch (1 or -1)
#define MC_SCARA_HOME_DIR_B         -1     // SCARA: direction the elbow moves toward its switch (1 or -1)
#define MC_SCARA_HOME_MAX_DEG       200.0f // SCARA: max joint travel searched before "endstop not found" (deg)
#define MC_POLAR_HOME_R_MM          150.0f // Polar: radius when the radial switch is pressed (mm). PLACEHOLDER
#define MC_POLAR_HOME_ANGLE_DEG     90.0f  // Polar: angle when the angular switch is pressed (deg). PLACEHOLDER (must be inside the cut range)
#define MC_POLAR_HOME_DIR_R         -1     // Polar: direction the radial axis moves toward its switch (1 or -1)
#define MC_POLAR_HOME_DIR_ANGLE     -1     // Polar: direction the angular axis moves toward its switch (1 or -1)
#define MC_POLAR_HOME_MAX_R_MM      400.0f // Polar: max radial travel searched (mm)
#define MC_POLAR_HOME_MAX_ANGLE_DEG 400.0f // Polar: max angular travel searched (deg)

#define MC_HV_DEFAULT_DIST_MM       30.0f  // Virtual mode: default distance of every carriage from its switch when virtual mode starts or is reset (mm)

// ===================== 15.7-C Bed Leveling of non-Cartesian mechanisms =====================
#define MC_MESH_NL_CENTER_X_MM      0.0f   // Non-linear mechanisms (Delta, SCARA, Polar): X center of the mesh grid in NOZZLE coordinates (mm)
#define MC_MESH_NL_CENTER_Y_MM      0.0f   // Non-linear mechanisms: Y center of the mesh grid in NOZZLE coordinates (mm)
#define MC_MESH_NL_HALF_X_MM        50.0f  // Non-linear mechanisms: half width of the mesh grid along X (mm)
#define MC_MESH_NL_HALF_Y_MM        50.0f  // Non-linear mechanisms: half width of the mesh grid along Y (mm)

#define MC_KINEMATICS      MC_KIN_CARTESIAN   // Real mechanism of this machine.
#if (MC_KINEMATICS != MC_KIN_CARTESIAN) && (MC_ENABLE_REAL_NONCARTESIAN == 0)
#error "MC_KINEMATICS: non-Cartesian mechanisms on real machine require MC_ENABLE_REAL_NONCARTESIAN 1."
#endif

// ---- Delta kinematics (step 15.4). Used only when the Delta mechanism is selected. ----
#define MC_DELTA_DIAGONAL_ROD       250.0f   // Length of each diagonal rod (mm), joint center to joint center
#define MC_DELTA_RADIUS             120.0f   // Horizontal distance from the bed center to each tower carriage joint, at the effector joint plane (mm)
#define MC_DELTA_HEIGHT             300.0f   // Nozzle Z (mm) when all carriages are at the homed (top) position. Used by homing in step 15.7
#define MC_DELTA_PRINTABLE_RADIUS   80.0f    // Radius of the printable circle around the center (mm). Used by soft limits in step 15.7
#define MC_DELTA_TOWER_ANGLE_A      210.0f   // Angle of tower A (motor A) in degrees (0 = +X axis, counter-clockwise)
#define MC_DELTA_TOWER_ANGLE_B      330.0f   // Angle of tower B (motor B) in degrees
#define MC_DELTA_TOWER_ANGLE_C      90.0f    // Angle of tower C (motor C) in degrees
#define MC_DELTA_RADIUS_TRIM_A      0.0f     // Radius correction of tower A (mm), added to MC_DELTA_RADIUS
#define MC_DELTA_RADIUS_TRIM_B      0.0f     // Radius correction of tower B (mm), added to MC_DELTA_RADIUS
#define MC_DELTA_RADIUS_TRIM_C      0.0f     // Radius correction of tower C (mm), added to MC_DELTA_RADIUS

// ---- SCARA kinematics (step 15.5). Used only when the SCARA mechanism is selected. ----
// Motor A = shoulder angle (deg), Motor B = elbow angle relative to arm 1 (deg), Motor C = Z height (mm).
// Steps per degree for A and B are stored in steps per mm for X and Y (mc_mode_spmm_get(0) and mc_mode_spmm_get(1)).
#define MC_SCARA_LINK1_MM           200.0f   // Length of arm 1, shoulder joint axis to elbow joint axis (mm)
#define MC_SCARA_LINK2_MM           150.0f   // Length of arm 2, elbow joint axis to nozzle tip (mm)
#define MC_SCARA_BASE_X_MM          0.0f     // Shoulder joint axis X in machine coordinates (mm)
#define MC_SCARA_BASE_Y_MM          -200.0f  // Shoulder joint axis Y in machine coordinates (mm)
#define MC_SCARA_ELBOW_SIGN         1        // Elbow angle sign: 1 or -1 (choice of elbow configuration)

// ---- Polar kinematics (step 15.6). Used only when the Polar mechanism is selected. ----
// Motor A = radius r from polar center (mm), Motor B = angle theta (deg), Motor C = Z height (mm).
// Motor B angle is kept in range [MC_POLAR_ANGLE_CUT_DEG, MC_POLAR_ANGLE_CUT_DEG + 360) deg.
#define MC_POLAR_CENTER_X_MM        0.0f     // Polar center (rotation axis) X coordinate in machine coordinates (mm)
#define MC_POLAR_CENTER_Y_MM        -150.0f  // Polar center (rotation axis) Y coordinate in machine coordinates (mm)
#define MC_POLAR_ANGLE_CUT_DEG      -90.0f   // Motor B angle cut-line in degrees. Range is [cut, cut+360) deg
#define MC_POLAR_MIN_RADIUS_MM      1.0f     // Minimum allowed radius. Closer than this to center, angle is undefined (mm)

// ---- Workspace limits for SCARA and Polar (step 15.7 part A) ----
#define MC_SCARA_WORK_MIN_RADIUS_MM 60.0f    // Minimum allowed distance of the nozzle from the SCARA shoulder axis (mm)
#define MC_SCARA_WORK_MAX_RADIUS_MM 340.0f   // Maximum allowed distance of the nozzle from the SCARA shoulder axis (mm)
#define MC_POLAR_WORK_MIN_RADIUS_MM 10.0f    // Minimum allowed radius from the polar center (mm)
#define MC_POLAR_WORK_MAX_RADIUS_MM 300.0f   // Maximum allowed radius from the polar center (mm)

#define MC_KIN_SEG_MM               2.0f     // Max length of one straight segment for non-linear mechanisms (Delta, later SCARA and Polar) (mm)
#define MC_KIN_MAX_SEGMENTS         1000U    // Max segments of one G0/G1 move. A longer move gets longer segments

// ===================== 33. Serial Log Default Level =====================
// Serial log default level after boot: 0 Error only, 1 up to Warn, 2 up to Info, 3 up to Debug.
// Can be changed temporarily by writing a different number to mc_dbg_log_level in debugger.
#define MC_LOG_LEVEL_DEFAULT            1

// ===================== Firmware retract (G10/G11/M207/M208) =====================
#define MC_RETRACT_LENGTH_MM           3.0f    // Default retract length (mm)
#define MC_RETRACT_FEED_MM_MIN         2400.0f // Default retract feedrate (mm/min)
#define MC_RETRACT_RECOVER_EXTRA_MM    0.0f    // Extra length added when recovering (mm)
#define MC_RETRACT_RECOVER_FEED_MM_MIN 2400.0f // Default recover feedrate (mm/min)
#define MC_RETRACT_MAX_MM              20.0f   // Largest accepted retract or recover length (mm)

// ===================== Arc moves (G2/G3) =====================
#define MC_ARC_SEGMENT_MM       1.0f   // Target length of one arc segment (mm)
#define MC_ARC_MIN_SEGMENTS     4      // Smallest number of segments per arc
#define MC_ARC_MAX_SEGMENTS     2000   // Upper limit of segments per arc
#define MC_ARC_CORRECTION_N     25     // Recompute exact sin and cos every N segments
#define MC_ARC_MIN_RADIUS_MM    0.01f  // Smaller radius is refused (mm)

static_assert((MC_DELTA_HOME_DIR == 1) || (MC_DELTA_HOME_DIR == -1), "MC_DELTA_HOME_DIR must be 1 or -1");
static_assert(MC_DELTA_HOME_MAX_MM > 0.0f, "MC_DELTA_HOME_MAX_MM must be positive");
static_assert(MC_DELTA_HOME_BACKOFF_MM > 0.0f, "MC_DELTA_HOME_BACKOFF_MM must be positive");
static_assert((MC_SCARA_HOME_DIR_A == 1) || (MC_SCARA_HOME_DIR_A == -1), "MC_SCARA_HOME_DIR_A must be 1 or -1");
static_assert((MC_SCARA_HOME_DIR_B == 1) || (MC_SCARA_HOME_DIR_B == -1), "MC_SCARA_HOME_DIR_B must be 1 or -1");
static_assert(MC_SCARA_HOME_MAX_DEG > 0.0f, "MC_SCARA_HOME_MAX_DEG must be positive");
static_assert((MC_POLAR_HOME_DIR_R == 1) || (MC_POLAR_HOME_DIR_R == -1), "MC_POLAR_HOME_DIR_R must be 1 or -1");
static_assert((MC_POLAR_HOME_DIR_ANGLE == 1) || (MC_POLAR_HOME_DIR_ANGLE == -1), "MC_POLAR_HOME_DIR_ANGLE must be 1 or -1");
static_assert(MC_POLAR_HOME_MAX_R_MM > 0.0f, "MC_POLAR_HOME_MAX_R_MM must be positive");
static_assert(MC_POLAR_HOME_MAX_ANGLE_DEG > 0.0f, "MC_POLAR_HOME_MAX_ANGLE_DEG must be positive");
static_assert((MC_POLAR_HOME_ANGLE_DEG >= MC_POLAR_ANGLE_CUT_DEG) && (MC_POLAR_HOME_ANGLE_DEG < (MC_POLAR_ANGLE_CUT_DEG + 360.0f)), "MC_POLAR_HOME_ANGLE_DEG must be within angle cut range");
static_assert(MC_MESH_NL_HALF_X_MM > 0.0f, "MC_MESH_NL_HALF_X_MM must be positive");
static_assert(MC_MESH_NL_HALF_Y_MM > 0.0f, "MC_MESH_NL_HALF_Y_MM must be positive");
static_assert((2.0f * MC_MESH_NL_HALF_X_MM) >= MC_MESH_MIN_SPAN_MM, "Mesh X span must be >= MC_MESH_MIN_SPAN_MM");
static_assert((2.0f * MC_MESH_NL_HALF_Y_MM) >= MC_MESH_MIN_SPAN_MM, "Mesh Y span must be >= MC_MESH_MIN_SPAN_MM");

// ===================== 33. Noise Sweep (step 16.1) =====================
#define MC_NOISE_LEG_STEPS            800U    // Steps per leg (max 2000)
#define MC_NOISE_PASS_MIN_MS          3000U   // Min duration per pass in mode 1 (ms)
#define MC_NOISE_START_HZ             100U    // Start rate for ramp per leg (Hz)
#define MC_NOISE_FEED_START_HZ        200U    // Mode 1 start speed (Hz)
#define MC_NOISE_FEED_STEP_HZ         200U    // Mode 1 step speed (Hz)
#define MC_NOISE_FEED_END_HZ          2000U   // Mode 1 end speed (Hz, <= kAxisMoveMaxRateHz)
#define MC_NOISE_FEED_ACCEL_SPS2      5000U   // Mode 1 leg acceleration (sps^2)
#define MC_NOISE_ACCEL_CRUISE_HZ      1000U   // Mode 2 cruise speed (Hz)
#define MC_NOISE_ACCEL_START_SPS2     500U    // Mode 2 start accel (sps^2)
#define MC_NOISE_ACCEL_STEP_SPS2      500U    // Mode 2 step accel (sps^2)
#define MC_NOISE_ACCEL_END_SPS2       10000U  // Mode 2 end accel (sps^2, <= kAxisAccelMaxSps2)
#define MC_NOISE_ACCEL_LEGS           4U      // Mode 2 leg count per pass (even)

// ===================== 34. Quiet Mode (step 16.2) =====================
#define MC_QUIET_DEFAULT_ENABLED      0       // 0 = disabled by default
#define MC_QUIET_FEED_PCT_DEFAULT     60      // Effective feedrate percentage in quiet mode
#define MC_QUIET_ACC_PCT_DEFAULT      50      // Effective accel percentage in quiet mode
#define MC_QUIET_PCT_MIN              10      // Minimum percentage limit
#define MC_QUIET_PCT_MAX              100     // Maximum percentage limit
#define MC_QUIET_ADDR                 640     // EEPROM start address for quiet mode record
#define MC_QUIET_MAGIC                0x444F4D51UL // Record magic number (letters QMOD)
#define MC_QUIET_FORMAT_VERSION       1       // Record format version
#define MC_QUIET_POLL_MS              5       // Task period for quiet mode EEPROM state machine (ms)
#define MC_QUIET_TIMEOUT_MS           500     // Max timeout for EEPROM store/load operation (ms)

// ===================== 35. Resonance Bands (step 16.3) =====================
#define MC_QUIET_BAND_MARGIN_PCT      2       // Margin percentage below lower band edge
#define MC_QUIET_BAND_MIN_MMPS        0.5f    // Min allowed band speed (mm/s)
#define MC_QUIET_BAND_MAX_MMPS        1000.0f // Max allowed band speed (mm/s)

// ===================== 36. Idle Motors (step 16.4) =====================
#define MC_QUIET_IDLE_XYE_S_DEFAULT   60U     // Default idle timeout for X, Y, E drivers (seconds, 0 = never)
#define MC_QUIET_IDLE_Z_S_DEFAULT     0U      // Default idle timeout for Z driver (seconds, 0 = never; caution: bed may drop)
#define MC_IDLE_MIN_S                 5U      // Minimum allowed idle timeout (seconds)
#define MC_IDLE_MAX_S                 3600U   // Maximum allowed idle timeout (seconds)
#define MC_IDLE_POLL_MS               100U    // Stepper idle monitor task period (ms)

static_assert(MC_NOISE_LEG_STEPS <= 2000U, "MC_NOISE_LEG_STEPS exceeds 2000");
static_assert(MC_NOISE_FEED_START_HZ <= MC_NOISE_FEED_END_HZ, "MC_NOISE_FEED_START_HZ > MC_NOISE_FEED_END_HZ");
static_assert(MC_NOISE_FEED_END_HZ <= 2000U, "MC_NOISE_FEED_END_HZ > kAxisMoveMaxRateHz");
static_assert(MC_NOISE_ACCEL_START_SPS2 <= MC_NOISE_ACCEL_END_SPS2, "MC_NOISE_ACCEL_START_SPS2 > MC_NOISE_ACCEL_END_SPS2");
static_assert(MC_NOISE_ACCEL_END_SPS2 <= 20000U, "MC_NOISE_ACCEL_END_SPS2 > kAxisAccelMaxSps2");
static_assert((MC_NOISE_ACCEL_LEGS % 2U) == 0U, "MC_NOISE_ACCEL_LEGS must be even");
static_assert(MC_QUIET_PCT_MIN <= MC_QUIET_FEED_PCT_DEFAULT && MC_QUIET_FEED_PCT_DEFAULT <= MC_QUIET_PCT_MAX, "Invalid MC_QUIET_FEED_PCT_DEFAULT");
static_assert(MC_QUIET_PCT_MIN <= MC_QUIET_ACC_PCT_DEFAULT && MC_QUIET_ACC_PCT_DEFAULT <= MC_QUIET_PCT_MAX, "Invalid MC_QUIET_ACC_PCT_DEFAULT");

