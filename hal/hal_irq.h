#pragma once
// Short interrupt lock, board-independent (step 5.7). No ST headers included here.
#include <stdint.h>

namespace mc {

// Disables all interrupts and returns previous state. Only for very short operations (few microseconds).
uint32_t mc_irq_save();
// Restores previous interrupt state returned by mc_irq_save. Safe for nesting.
void mc_irq_restore(uint32_t state);

}  // namespace mc
