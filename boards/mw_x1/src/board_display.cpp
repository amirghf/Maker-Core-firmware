// Display implementation for MW-X1 board: MKS TS35 V2 display with ST7796S chip on SPI1.
// Only boards folder is allowed to include ST headers.
#include "hal_display.h"
#include "hal_gpio.h"
#include "pins.h"   // Also includes stm32f4xx_hal.h
#include "spi.h"    // CubeMX generated hspi1

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile int      mc_dbg_tft_init_ok   = -1;  // -1 = Not tested yet, 1 = Initialization succeeded, 0 = Transmit failed
volatile uint32_t mc_dbg_tft_spi_fail  = 0;   // Number of SPI transmissions that failed
}

namespace mc {
namespace {

constexpr uint16_t kWidth        = 480U;
constexpr uint16_t kHeight       = 320U;
constexpr uint32_t kSpiTimeoutMs = 50U;
constexpr uint8_t  kMadctl       = 0x28U;  // Landscape orientation, BGR color order (confirmed on this board)
constexpr uint16_t kChunkPixels  = 128U;   // Number of pixels in each transmit packet
constexpr uint32_t kSpiPrescaler = SPI_BAUDRATEPRESCALER_4;   // Display SPI speed (21 MHz). Change to SPI_BAUDRATEPRESCALER_8 if noise occurs.

bool g_ready = false;

// Transmits a packet over SPI1. Caller configures CS and RS.
bool spi_send(const uint8_t* data, uint16_t len) {
    if (HAL_SPI_Transmit(&hspi1, const_cast<uint8_t*>(data), len, kSpiTimeoutMs) != HAL_OK) {
        mc_dbg_tft_spi_fail = mc_dbg_tft_spi_fail + 1U;
        return false;
    }
    return true;
}

// Configures SPI1 speed (BR bits in CR1 only).
void set_spi_speed(uint32_t prescaler) {
    __HAL_SPI_DISABLE(&hspi1);
    MODIFY_REG(hspi1.Instance->CR1, SPI_CR1_BR, prescaler);
    hspi1.Init.BaudRatePrescaler = prescaler;
    __HAL_SPI_ENABLE(&hspi1);
}

// Transmits a command and (optionally) its data.
void write_cmd(uint8_t cmd, const uint8_t* data, uint16_t len) {
    mc_gpio_write(PinId::LcdCs, false);
    mc_gpio_write(PinId::LcdRs, false);   // RS LOW = Command
    (void)spi_send(&cmd, 1U);
    if ((len > 0U) && (data != nullptr)) {
        mc_gpio_write(PinId::LcdRs, true); // RS HIGH = Data
        (void)spi_send(data, len);
    }
    mc_gpio_write(PinId::LcdCs, true);
}

// A step in the initialization sequence.
struct InitStep {
    uint8_t cmd;
    uint8_t len;
    uint8_t data[14];
    uint8_t delay_ms;   // Delay after this step
};

// ST7796S initialization sequence
constexpr InitStep kInit[] = {
    { 0x01U, 0U, {0}, 150U },                                   // Software reset
    { 0x11U, 0U, {0}, 150U },                                   // Sleep out
    { 0xF0U, 1U, { 0xC3U }, 0U },                               // Command section 2 unlock (part 1)
    { 0xF0U, 1U, { 0x96U }, 0U },                               // Command section 2 unlock (part 2)
    { 0x36U, 1U, { kMadctl }, 0U },                             // Display direction
    { 0x3AU, 1U, { 0x55U }, 0U },                               // RGB565 pixel format
    { 0xB4U, 1U, { 0x01U }, 0U },                               // Column inversion
    { 0xB6U, 3U, { 0x80U, 0x02U, 0x3BU }, 0U },                 // Display control
    { 0xE8U, 8U, { 0x40U, 0x8AU, 0x00U, 0x00U, 0x29U, 0x19U, 0xA5U, 0x33U }, 0U },
    { 0xC1U, 1U, { 0x06U }, 0U },                               // Power control
    { 0xC2U, 1U, { 0xA7U }, 0U },
    { 0xC5U, 1U, { 0x18U }, 120U },                             // VCOM
    { 0xE0U, 14U, { 0xF0U, 0x09U, 0x0BU, 0x06U, 0x04U, 0x15U, 0x2FU,
                    0x54U, 0x42U, 0x3CU, 0x17U, 0x14U, 0x18U, 0x1BU }, 0U },  // Positive gamma
    { 0xE1U, 14U, { 0xE0U, 0x09U, 0x0BU, 0x06U, 0x04U, 0x03U, 0x2BU,
                    0x43U, 0x42U, 0x3BU, 0x16U, 0x14U, 0x17U, 0x1BU }, 120U }, // Negative gamma
    { 0xF0U, 1U, { 0x3CU }, 0U },                               // Command section 2 lock (part 1)
    { 0xF0U, 1U, { 0x69U }, 120U },                             // Command section 2 lock (part 2)
    { 0x20U, 0U, {0}, 0U },                                     // Inversion OFF (colors corrected this way on actual display)
    { 0x29U, 0U, {0}, 50U }                                     // Display ON
};

// Sets the writing window and sends pixel write start command.
// After that CS stays LOW and RS stays HIGH so caller can send pixel data.
void begin_pixels(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    const uint8_t col[4] = {
        static_cast<uint8_t>(x0 >> 8), static_cast<uint8_t>(x0 & 0xFFU),
        static_cast<uint8_t>(x1 >> 8), static_cast<uint8_t>(x1 & 0xFFU)
    };
    const uint8_t row[4] = {
        static_cast<uint8_t>(y0 >> 8), static_cast<uint8_t>(y0 & 0xFFU),
        static_cast<uint8_t>(y1 >> 8), static_cast<uint8_t>(y1 & 0xFFU)
    };
    write_cmd(0x2AU, col, 4U);   // Column range
    write_cmd(0x2BU, row, 4U);   // Row range

    const uint8_t ramwr = 0x2CU;
    mc_gpio_write(PinId::LcdCs, false);
    mc_gpio_write(PinId::LcdRs, false);
    (void)spi_send(&ramwr, 1U);
    mc_gpio_write(PinId::LcdRs, true);
}

}  // namespace

bool mc_display_init() {
    g_ready = false;
    const uint32_t fail_before = mc_dbg_tft_spi_fail;

    // Make pins output and set safe state: CS pins HIGH and backlight OFF.
    mc_gpio_set_mode(PinId::LcdCs,   PinMode::Output);
    mc_gpio_set_mode(PinId::LcdRs,   PinMode::Output);
    mc_gpio_set_mode(PinId::LcdRes,  PinMode::Output);
    mc_gpio_set_mode(PinId::LcdBlk,  PinMode::Output);
    mc_gpio_set_mode(PinId::TouchCs, PinMode::Output);
    mc_gpio_write(PinId::LcdBlk,  false);
    mc_gpio_write(PinId::LcdCs,   true);
    mc_gpio_write(PinId::TouchCs, true);   // Touch is on same SPI; do not select
    mc_gpio_write(PinId::LcdRs,   true);

    // Hardware reset
    mc_gpio_write(PinId::LcdRes, true);
    HAL_Delay(5U);
    mc_gpio_write(PinId::LcdRes, false);
    HAL_Delay(20U);
    mc_gpio_write(PinId::LcdRes, true);
    HAL_Delay(150U);

    set_spi_speed(kSpiPrescaler);

    for (const InitStep& s : kInit) {
        write_cmd(s.cmd, s.data, s.len);
        if (s.delay_ms > 0U) { HAL_Delay(s.delay_ms); }
    }

    const bool ok = (mc_dbg_tft_spi_fail == fail_before);
    mc_dbg_tft_init_ok = ok ? 1 : 0;
    g_ready = ok;
    return ok;
}

void mc_display_backlight(bool on) {
    mc_gpio_write(PinId::LcdBlk, on);
}

uint16_t mc_display_width() {
    return kWidth;
}

uint16_t mc_display_height() {
    return kHeight;
}

void mc_display_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (!g_ready) { return; }
    if ((x >= kWidth) || (y >= kHeight) || (w == 0U) || (h == 0U)) { return; }
    if ((static_cast<uint32_t>(x) + w) > kWidth)  { w = static_cast<uint16_t>(kWidth - x); }
    if ((static_cast<uint32_t>(y) + h) > kHeight) { h = static_cast<uint16_t>(kHeight - y); }

    // A packet full of the same color (high byte first)
    uint8_t buf[kChunkPixels * 2U];
    for (uint16_t i = 0U; i < kChunkPixels; i = static_cast<uint16_t>(i + 1U)) {
        buf[2U * i]      = static_cast<uint8_t>(color >> 8);
        buf[(2U * i) + 1U] = static_cast<uint8_t>(color & 0xFFU);
    }

    begin_pixels(x, y, static_cast<uint16_t>(x + w - 1U), static_cast<uint16_t>(y + h - 1U));
    uint32_t remaining = static_cast<uint32_t>(w) * h;
    while (remaining > 0U) {
        const uint16_t n = (remaining > kChunkPixels) ? kChunkPixels : static_cast<uint16_t>(remaining);
        (void)spi_send(buf, static_cast<uint16_t>(n * 2U));
        remaining -= n;
    }
    mc_gpio_write(PinId::LcdCs, true);
}

void mc_display_fill_screen(uint16_t color) {
    mc_display_fill_rect(0U, 0U, kWidth, kHeight, color);
}

void mc_display_write_pixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels) {
    if (!g_ready) { return; }
    if ((pixels == nullptr) || (w == 0U) || (h == 0U)) { return; }
    if ((static_cast<uint32_t>(x) + w) > kWidth)  { return; }
    if ((static_cast<uint32_t>(y) + h) > kHeight) { return; }

    uint8_t buf[kChunkPixels * 2U];
    begin_pixels(x, y, static_cast<uint16_t>(x + w - 1U), static_cast<uint16_t>(y + h - 1U));
    uint32_t remaining = static_cast<uint32_t>(w) * h;
    uint32_t index = 0U;
    while (remaining > 0U) {
        const uint16_t n = (remaining > kChunkPixels) ? kChunkPixels : static_cast<uint16_t>(remaining);
        for (uint16_t i = 0U; i < n; i = static_cast<uint16_t>(i + 1U)) {
            const uint16_t c = pixels[index + i];
            buf[2U * i]        = static_cast<uint8_t>(c >> 8);
            buf[(2U * i) + 1U] = static_cast<uint8_t>(c & 0xFFU);
        }
        (void)spi_send(buf, static_cast<uint16_t>(n * 2U));
        index += n;
        remaining -= n;
    }
    mc_gpio_write(PinId::LcdCs, true);
}

}  // namespace mc
