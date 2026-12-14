// MW-X1 board name for core (core does not have access to board_info.h).
#include "hal_board.h"
#include "board_info.h"

namespace mc {

const char* mc_board_name() {
    return MC_BOARD_NAME;
}

}  // namespace mc
