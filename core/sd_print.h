#pragma once
// File execution from SD card / file system (steps 12.3, 12.5, 12.6, 12.7).
// No ST or ff.h headers included here.
#include <stdint.h>
#include "hal_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

// File print debug variables (defined in core/sd_print.cpp)
extern volatile uint32_t mc_dbg_523_sdp_state;
extern volatile uint32_t mc_dbg_524_sdp_pos;
extern volatile uint32_t mc_dbg_525_sdp_size;
extern volatile uint32_t mc_dbg_526_sdp_lines;
extern volatile uint32_t mc_dbg_527_sdp_err_cnt;
extern volatile uint32_t mc_dbg_528_sdp_skip_cnt;
extern volatile uint32_t mc_dbg_529_sdp_req;
extern volatile uint32_t mc_dbg_530_sdp_pause_cnt;
extern volatile uint32_t mc_dbg_531_sdp_resume_cnt;
extern volatile uint32_t mc_dbg_532_sdp_stop_cnt;
extern volatile uint32_t mc_dbg_533_sdp_pct;
extern volatile uint32_t mc_dbg_534_sdp_pct_src;
extern volatile uint32_t mc_dbg_535_sdp_elapsed_s;
extern volatile uint32_t mc_dbg_536_sdp_remain_min;
extern volatile uint32_t mc_dbg_537_sdp_lost_cnt;
extern volatile uint32_t mc_dbg_538_sdp_fake_lost;
extern volatile uint32_t mc_dbg_546_sdp_exec_pos;
extern volatile uint32_t mc_dbg_547_sdp_inflight;

#ifdef __cplusplus
}
#endif

namespace mc {

enum class SdPrintState : uint8_t {
    Idle     = 0,
    Selected = 1,
    Printing = 2,
    Paused   = 3,
    Done     = 4,
    Aborted  = 5
};

void mc_sdprint_init();
void mc_sdprint_poll();

bool mc_sdprint_select(FsVolume v, const char* name);
bool mc_sdprint_start();
bool mc_sdprint_pause();
bool mc_sdprint_seek(uint32_t pos);
void mc_sdprint_abort();

SdPrintState mc_sdprint_state();
bool mc_sdprint_active();  // Printing or Paused

uint32_t    mc_sdprint_pos();
uint32_t    mc_sdprint_size();
const char* mc_sdprint_name();
FsVolume    mc_sdprint_volume();

void        mc_sdprint_note_line_done();

uint8_t  mc_sdprint_percent();
uint32_t mc_sdprint_elapsed_s();
uint32_t mc_sdprint_remaining_min();
void     mc_sdprint_set_progress(int32_t percent, int32_t remain_min);
void     mc_sdprint_set_m27_interval(uint16_t interval_s);

}  // namespace mc
