#pragma once
// Firmware Retract and Recover (G10, G11, M207, M208).
// Maintains state only, executes E motion via mc_gmove_run.
// No ST headers included here.
#include <stdint.h>
#include "gcode_handlers.h"
#include "gcode_parser.h"
#include "../config/mc_config.h"

namespace mc {

// Resets retract state and parameters to defaults. Call on boot.
void mc_fw_retract_init();

// Aborts active firmware retract operation without resetting M207/M208 parameters (step 15.7).
void mc_fw_retract_abort();

// M207: Set/get retract length (mm) and feedrate (mm/min).
float mc_fw_retract_length_get();
bool  mc_fw_retract_length_set(float mm);
float mc_fw_retract_feed_get();
bool  mc_fw_retract_feed_set(float mm_min);

// M208: Set/get recover extra length (mm) and feedrate (mm/min).
float mc_fw_retract_recover_extra_get();
bool  mc_fw_retract_recover_extra_set(float mm);
float mc_fw_retract_recover_feed_get();
bool  mc_fw_retract_recover_feed_set(float mm_min);

// State query and manual override
bool mc_fw_retract_is_retracted();
void mc_fw_retract_set_retracted(bool retracted);

// Handlers for G10 and G11
GcodeStatus mc_fw_retract_exec_g10(bool first_call);
GcodeStatus mc_fw_retract_exec_g11(bool first_call);

}  // namespace mc
