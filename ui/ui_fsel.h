#pragma once
// andand  select file (step 12.8).
// Uses core and hal headers only. No ST headers included here.
#include <stdint.h>
#include "../hal/hal_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

//  with andand select file (step 12.8)
extern volatile uint32_t mc_dbg_539_fsel_total;     // Read-only: Count of G-code files list current
extern volatile uint32_t mc_dbg_540_fsel_cursor;    // Read-only: index file highlighted (from 0); 255 = BACK
extern volatile uint32_t mc_dbg_541_fsel_pick_cnt;  // Read-only: Count of successful selections file
extern volatile uint32_t mc_dbg_542_fsel_pick_res;  // Read-only: result  select: 0 and failed, 1 and, 2 from failed, 3 inand  is not, 4 print  
extern volatile uint32_t mc_dbg_543_fsel_vol;       // Read-only: inand screen from: 0 , 1 SD, 2 USB
extern volatile uint32_t mc_dbg_663_fsel_enc_rev;   // Read-only: 1 = encoder click direction is inverted on file list page, 0 = normal (step 15.7)

#ifdef __cplusplus
}

namespace mc {

enum class FselResult : uint8_t {
    Stay   = 0,
    Back   = 1,
    Picked = 2
};

// and screen select file
void mc_ui_fsel_open(FsVolume v, const char* title, uint16_t accent_color);

// and ‌step andand select file
FselResult mc_ui_fsel_poll();

}  // namespace mc
#endif
