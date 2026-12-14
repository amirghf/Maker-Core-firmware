// Checks and initial settings before SD/OTG print (step 13.5). No ST header is included here.
#include "print_prep.h"
#include "../config/mc_config.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "motion_cmd.h"
#include "command_queue.h"
#include "gcode_parser.h"
#include "thermistor.h"
#include "filament_sensor.h"
#include "homing.h"
#include "zcomp.h"
#include "../gcode/gcode_dispatch.h"

extern "C" {
volatile uint32_t mc_dbg_577_prep_result  = 0U; // Read-only: 0 not executed, 1 success, 2 sensor, 3 no filament, 4 busy
volatile uint32_t mc_dbg_578_prep_home_cnt = 0U; // Read-only: auto G28 count
volatile uint32_t mc_dbg_579_prep_run_cnt  = 0U; // Read-only: initial prep execution count
}

namespace mc {

PctlResult mc_prep_check() {
    if (MC_PREPRINT_CHECK_ENABLE == 0) {
        mc_dbg_577_prep_result = 1U;
        return PctlResult::Ok;
    }

    // 1) If motion or command busy or queue not empty: WrongState
    if (mc_motion_busy() || mc_dispatch_busy() || !mc_cmdq_empty()) {
        mc_dbg_577_prep_result = 4U; // Busy
        return PctlResult::WrongState;
    }

    // 2) If temp sensor not working: PrepSensor
    int32_t t_ex = 0;
    int32_t t_bed = 0;
    const bool ex_ok  = mc_temp_get_x10(AdcChannel::TempExtruder, &t_ex);
    const bool bed_ok = mc_temp_get_x10(AdcChannel::TempBed, &t_bed);
    if (!ex_ok || !bed_ok) {
        mc_dbg_577_prep_result = 2U; // Sensor
        return PctlResult::PrepSensor;
    }

    // 3) If filament sensor enabled and filament empty: NoFilament
    if (mc_filament_runout_enabled() && mc_filament_empty()) {
        mc_dbg_577_prep_result = 3U; // No filament
        return PctlResult::NoFilament;
    }

    mc_dbg_577_prep_result = 1U; // Success
    return PctlResult::Ok;
}

void mc_prep_apply() {
    // 1) Basic settings
    mc_mode_relative_set(false);
    mc_mode_e_relative_set(false);
    mc_position_set(kAxisE, 0.0f);
    mc_motion_speed_factor_set(100U);
    mc_motion_flow_factor_set(100U);

#if (MC_BABY_RESET_ON_PRINT_START == 1)
    mc_zcomp_baby_reset();
#endif

    mc_dbg_579_prep_run_cnt = mc_dbg_579_prep_run_cnt + 1U;

    // 2) Auto G28 homing if needed
    if ((MC_PREPRINT_AUTO_HOME == 1) && ((mc_homing_homed_mask() & 7U) != 7U)) {
        GcodeCommand cmd = {};
        if (mc_gcode_parse("G28", cmd) == GcodeResult::Ok) {
            cmd.source = 2U; // Internal pre-print command
            if (mc_cmdq_push(cmd)) {
                mc_dbg_578_prep_home_cnt = mc_dbg_578_prep_home_cnt + 1U;
            }
        }
    }
}

}  // namespace mc
