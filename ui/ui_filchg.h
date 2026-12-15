#pragma once
// screen and filament (step 9.1).
// No ST headers included here.
#include <stdint.h>

namespace mc {

enum class FilChgUiResult : uint8_t {
    Stay = 0,
    Done = 1
};

void mc_ui_filchg_open();
FilChgUiResult mc_ui_filchg_poll();

}  // namespace mc
