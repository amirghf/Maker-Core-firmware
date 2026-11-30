#pragma once
// اجرای فایل از کارت SD / سیستم‌فایل (بند ۱۲.۳، ۱۲.۵، ۱۲.۶، ۱۲.۷).
// هیچ هدر ST یا ff.h اینجا include نمی‌شود.
#include <stdint.h>
#include "hal_fs.h"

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
bool mc_sdprint_active();  // Printing یا Paused

uint32_t    mc_sdprint_pos();
uint32_t    mc_sdprint_size();
const char* mc_sdprint_name();

uint8_t  mc_sdprint_percent();
uint32_t mc_sdprint_elapsed_s();
uint32_t mc_sdprint_remaining_min();
void     mc_sdprint_set_progress(int32_t percent, int32_t remain_min);
void     mc_sdprint_set_m27_interval(uint16_t interval_s);

}  // namespace mc
