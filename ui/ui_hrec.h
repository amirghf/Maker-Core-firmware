#pragma once
// screen error  continue heating (step 13.4). No ST headers included here.
#include <stdint.h>

namespace mc {

enum class HrecUiResult : uint8_t {
    Stay = 0,
    Done = 1
};

void mc_ui_hrec_open();
HrecUiResult mc_ui_hrec_poll();

}  // namespace mc
