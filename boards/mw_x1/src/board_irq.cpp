// hal_irq.h implementation for MW-X1 board (step 5.7). Only boards folder is allowed to include ST headers.
#include "hal_irq.h"
#include "stm32f4xx_hal.h"

namespace mc {

uint32_t mc_irq_save() {
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

void mc_irq_restore(uint32_t state) {
    if (state == 0U) {
        __enable_irq();
    }
}

}  // namespace mc
