// Virtual USB (CDC) serial communication implementation for MW-X1 board.
// Only boards folder is allowed to include ST headers.
#include "hal_serial.h"
#include "hal_time.h"
#include "pins.h"
#include "board_info.h"                    // boards/mw_x1 folder is in include path
#include "../../../config/mc_version.h"    // config folder is not in include path; relative path from this file
#include "usbd_cdc_if.h"                   // CDC_Transmit_FS and USB headers

extern "C" {
extern USBD_HandleTypeDef hUsbDeviceFS;    // Defined in usb_device.c

// Debug variables; visible in CubeIDE Live Expressions.
volatile int      mc_dbg_usb_connected = 0;  // 1 = Port opened by PC
volatile uint32_t mc_dbg_usb_rx_total  = 0;  // Total bytes received
volatile uint32_t mc_dbg_usb_rx_dropped = 0; // Bytes dropped due to buffer full
}

namespace mc {
namespace {

constexpr uint16_t kRxSize      = 256;  // Must be a power of 2
constexpr uint16_t kTxChunk     = 64;   // Max chunk size for transmission
constexpr uint32_t kTxTimeoutMs = 50;   // Max wait time for previous transmission to finish

uint8_t           g_rx[kRxSize];
volatile uint16_t g_rx_head = 0;        // Written only by interrupt
volatile uint16_t g_rx_tail = 0;        // Read only by main loop
volatile uint8_t  g_dtr     = 0;        // DTR state
uint8_t           g_tx[kTxChunk];       // Transmit buffer (must not change until transmission finishes)
bool              g_was_connected = false;

// Is USB fully configured? (Do not access CDC_Transmit_FS before this)
inline bool usb_configured() {
    return hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED;
}

}  // namespace

bool mc_serial_connected() {
    return usb_configured() && (g_dtr != 0U);
}

uint16_t mc_serial_available() {
    return static_cast<uint16_t>((g_rx_head - g_rx_tail) & (kRxSize - 1U));
}

bool mc_serial_read(uint8_t& out) {
    if (g_rx_tail == g_rx_head) { return false; }
    out = g_rx[g_rx_tail];
    g_rx_tail = static_cast<uint16_t>((g_rx_tail + 1U) & (kRxSize - 1U));
    return true;
}

bool mc_serial_write(const uint8_t* data, uint16_t len) {
    if (data == nullptr) { return false; }
    uint16_t sent = 0;
    while (sent < len) {
        if (!mc_serial_connected()) { return false; }
        USBD_CDC_HandleTypeDef* hcdc = static_cast<USBD_CDC_HandleTypeDef*>(hUsbDeviceFS.pClassData);
        if (hcdc == nullptr) { return false; }
        // Wait until previous transmit completes (g_tx buffer is in use)
        const uint32_t t0 = mc_millis();
        while (hcdc->TxState != 0U) {
            if (mc_time_elapsed_ms(t0, kTxTimeoutMs)) { return false; }
        }
        uint16_t n = static_cast<uint16_t>(len - sent);
        if (n > kTxChunk) { n = kTxChunk; }
        for (uint16_t i = 0; i < n; ++i) {
            g_tx[i] = data[sent + i];
        }
        if (CDC_Transmit_FS(g_tx, n) != USBD_OK) { return false; }
        sent = static_cast<uint16_t>(sent + n);
    }
    return true;
}

bool mc_serial_print(const char* text) {
    if (text == nullptr) { return false; }
    uint16_t len = 0;
    while (text[len] != '\0') { ++len; }
    return mc_serial_write(reinterpret_cast<const uint8_t*>(text), len);
}

void mc_serial_poll() {
    const bool now = mc_serial_connected();
    mc_dbg_usb_connected = now ? 1 : 0;

    // Just connected: send startup message
    if (now && !g_was_connected) {
        // Standard greeting like Marlin: recognized by hosts like Pronterface and OctoPrint (step 3.8)
        mc_serial_print("start\r\n");
        mc_serial_print(MC_FIRMWARE_NAME " " MC_VERSION_STRING " | " MC_BOARD_NAME "\r\n");
    }
    g_was_connected = now;

    uint8_t b = 0;
    if (!now) {
        // Nobody listening; discard stale received data
        while (mc_serial_read(b)) { }
        return;
    }

    // Received bytes are not removed here; reading them is handled by core/line_reader.
}

}  // namespace mc

extern "C" void mc_serial_rx_c(const uint8_t* data, uint32_t len) {
    // This function is inside USB interrupt; must stay very short.
    for (uint32_t i = 0; i < len; ++i) {
        const uint16_t next = static_cast<uint16_t>((mc::g_rx_head + 1U) & (mc::kRxSize - 1U));
        if (next == mc::g_rx_tail) {
            mc_dbg_usb_rx_dropped = mc_dbg_usb_rx_dropped + 1U;  // Queue full
            continue;
        }
        mc::g_rx[mc::g_rx_head] = data[i];
        mc::g_rx_head = next;
        mc_dbg_usb_rx_total = mc_dbg_usb_rx_total + 1U;
    }
}

extern "C" void mc_serial_dtr_c(int dtr) {
    mc::g_dtr = (dtr != 0) ? 1U : 0U;
}

extern "C" void mc_serial_poll_c(void) {
    mc::mc_serial_poll();
}
