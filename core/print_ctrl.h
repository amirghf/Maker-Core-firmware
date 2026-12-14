#pragma once
// Print control: centralized management of START, PAUSE, STOP commands (step 12.10).
// No ST header is included here.
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Print control debug variables (step 12.10)
extern volatile uint32_t mc_dbg_548_pctl_last_act;  // Read-only: last successful action: 0 none, 1 start, 2 pause, 3 resume, 4 stop
extern volatile uint32_t mc_dbg_549_pctl_last_from; // Read-only: last action source: 1 screen, 2 physical key
extern volatile uint32_t mc_dbg_550_pctl_refuse;    // Read-only: last refusal: 0 none, 1 Killed, 2 NoFile, 3 FilChange, 4 WrongState, 5 StartFailed, 6 PrepSensor, 7 NoFilament
extern volatile uint32_t mc_dbg_562_pctl_refuse_from; // Read-only: last refusal source: 0 none, 1 screen, 2 physical key

#ifdef __cplusplus
}

namespace mc {

enum class PctlFrom : uint8_t {
    Screen = 1,
    Key    = 2
};

enum class PctlResult : uint8_t {
    Ok          = 0,
    Killed      = 1,
    NoFile      = 2,
    FilChange   = 3,
    WrongState  = 4,
    StartFailed = 5,
    PrepSensor  = 6,
    NoFilament  = 7
};

PctlResult mc_pctl_start(PctlFrom from);
PctlResult mc_pctl_pause(PctlFrom from);
PctlResult mc_pctl_stop(PctlFrom from);

uint32_t   mc_pctl_refuse_seq();
PctlResult mc_pctl_last_refuse();
PctlFrom   mc_pctl_last_refuse_from();

}  // namespace mc
#endif
