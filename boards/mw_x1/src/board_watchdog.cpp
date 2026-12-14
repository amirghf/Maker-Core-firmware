// Watchdog implementation for MW-X1 board with IWDG (LSI clock approx 32 kHz).
// Only boards folder is allowed to include ST headers.
#include "hal_watchdog.h"
#include "pins.h"   // Also includes stm32f4xx_hal.h

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile int      mc_dbg_wdt_active     = 0;  // 1 = Watchdog is active
volatile int      mc_dbg_wdt_was_reset  = 0;  // 1 = Last reset was caused by Watchdog
volatile uint32_t mc_dbg_wdt_timeout_ms = 0;  // Requested timeout in milliseconds
}

namespace mc {
namespace {

bool g_active    = false;
bool g_was_reset = false;

// Prescaler 64: LSI clock approx 32 kHz becomes approx 500 Hz (each tick approx 2 ms).
// Note: LSI on this chip has wide tolerance, so actual time can vary approx 0.5x to 1.5x.
constexpr uint32_t kPrescalerValue = 4U;   // PR register value for divide by 64
constexpr uint32_t kMsPerTick      = 2U;
constexpr uint32_t kMinTimeoutMs   = 100U;
constexpr uint32_t kMaxTimeoutMs   = 8000U;

}  // namespace

void mc_watchdog_start(uint32_t timeout_ms) {
    if (g_active) { return; }

    // Read previous reset reason and clear flags
    g_was_reset = ((RCC->CSR & RCC_CSR_IWDGRSTF) != 0U);
    RCC->CSR |= RCC_CSR_RMVF;
    mc_dbg_wdt_was_reset = g_was_reset ? 1 : 0;

    // Freeze Watchdog when CPU is stopped by debugger (breakpoint)
    DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;

    if (timeout_ms < kMinTimeoutMs) { timeout_ms = kMinTimeoutMs; }
    if (timeout_ms > kMaxTimeoutMs) { timeout_ms = kMaxTimeoutMs; }
    mc_dbg_wdt_timeout_ms = timeout_ms;
    const uint32_t reload = timeout_ms / kMsPerTick;   // Max 4000, under allowed 4095

    IWDG->KR = 0xCCCCU;            // Start Watchdog (LSI also automatically turns ON)
    IWDG->KR = 0x5555U;            // Enable write access to PR and RLR
    IWDG->PR = kPrescalerValue;
    IWDG->RLR = reload;

    // Wait for values to be updated (max 100 ms)
    const uint32_t t0 = HAL_GetTick();
    while ((IWDG->SR != 0U) && ((HAL_GetTick() - t0) < 100U)) {
    }
    IWDG->KR = 0xAAAAU;            // Reload counter with new value

    g_active = true;
    mc_dbg_wdt_active = 1;
}

void mc_watchdog_feed() {
    if (!g_active) { return; }
    IWDG->KR = 0xAAAAU;
}

bool mc_watchdog_active() {
    return g_active;
}

bool mc_watchdog_was_reset() {
    return g_was_reset;
}

}  // namespace mc

extern "C" void mc_watchdog_start_c(uint32_t timeout_ms) {
    mc::mc_watchdog_start(timeout_ms);
}
