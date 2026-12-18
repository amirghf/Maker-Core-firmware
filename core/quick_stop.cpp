// STOP: Moves and queues are aborted, extruder and bed heaters and fan are turned off, and motors are disabled (steps 8.16.5 and 10.14).
// No ST headers included here.
#include "quick_stop.h"
#include "step_gen.h"
#include "axis_move.h"
#include "motion_queue.h"
#include "planner.h"
#include "command_queue.h"
#include "error.h"
#include "homing.h"
#include "probe.h"
#include "temp_wait.h"
#include "pid_autotune.h"
#include "heat_recover.h"
#include "filament_change.h"
#include "filament_load.h"
#include "filament_runout.h"
#include "sd_print.h"
#include "heater_ex.h"
#include "heater_bed.h"
#include "output_pwm.h"
#include "stepper_out.h"
#include "endstop_guard.h"  // step 10.14
#include "fw_retract.h"
#include "arc.h"
#include "../gcode/gcode_dispatch.h"

extern "C" {
volatile uint32_t mc_dbg_489_qstop_sync_cnt = 0U; // Read-only: Number of times logical position was rebuilt from real steps after quick stop (step 10.14)
}

namespace mc {

void mc_quick_stop() {
    if (mc_is_killed()) { return; }

    // 1) Stop step generator and current move
    mc_stepgen_stop();
    mc_axis_move_abort();

    // 2) Clear motion and planner queues
    mc_mq_clear();
    mc_plan_clear();

    // step 10.14: Rebuild logical position from real motor steps (like Marlin after quickstop)
    mc_eguard_resync();
    mc_dbg_489_qstop_sync_cnt = mc_dbg_489_qstop_sync_cnt + 1U;

    // 3) Clear command queue and abort executing command
    mc_cmdq_clear();
    mc_dispatch_abort();

    // 4) Reset long-running command module states to initial/idle
    mc_homing_init();
    mc_probe_init();
    mc_temp_wait_abort();
    mc_autotune_release();
    mc_hrec_abort();
    mc_filchg_abort();
    mc_fload_abort();
    mc_filrun_abort();
    mc_sdprint_abort();
    mc_fw_retract_abort();
    mc_arc_abort();

    // 5) Turn off heaters and fan, and disable motors
    (void)mc_heater_ex_set_target_x10(0);
    (void)mc_heater_bed_set_target_x10(0);
    mc_fan_set(0);
    mc_motor_disable_all();
}

}  // namespace mc
