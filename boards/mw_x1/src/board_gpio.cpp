// GPIO implementation for MW-X1 board. Only boards folder is allowed to include ST headers.
#include "hal_gpio.h"
#include "pins.h"

// Debug variables; visible in CubeIDE Live Expressions.
extern "C" {
volatile int mc_gpio_selftest_ok = 0;  // 1 = Auto test passed
volatile int mc_dbg_key_start = -1;    // START pin level (released = 1, pressed = 0)
volatile int mc_dbg_key_stop  = -1;    // STOP pin level (released = 1, pressed = 0)
volatile int mc_dbg_enc_btn   = -1;    // Encoder button level (released = 1, pressed = 0)
}

namespace mc {
namespace {

struct PinDef {
    GPIO_TypeDef* port;
    uint16_t      pin;
};

// Order matches enum class PinId in hal_gpio.h exactly
const PinDef kPins[] = {
    { MC_X_STEP_PORT, MC_X_STEP_PIN }, { MC_X_DIR_PORT, MC_X_DIR_PIN }, { MC_X_EN_PORT, MC_X_EN_PIN },
    { MC_Y_STEP_PORT, MC_Y_STEP_PIN }, { MC_Y_DIR_PORT, MC_Y_DIR_PIN }, { MC_Y_EN_PORT, MC_Y_EN_PIN },
    { MC_Z_STEP_PORT, MC_Z_STEP_PIN }, { MC_Z_DIR_PORT, MC_Z_DIR_PIN }, { MC_Z_EN_PORT, MC_Z_EN_PIN },
    { MC_EX_STEP_PORT, MC_EX_STEP_PIN }, { MC_EX_DIR_PORT, MC_EX_DIR_PIN }, { MC_EX_EN_PORT, MC_EX_EN_PIN },
    { MC_HEATER_EX_PORT, MC_HEATER_EX_PIN }, { MC_HEATER_BED_PORT, MC_HEATER_BED_PIN },
    { MC_FAN_FILAMENT_PORT, MC_FAN_FILAMENT_PIN },
    { MC_BUZZER_PORT, MC_BUZZER_PIN }, { MC_LCD_BLK_PORT, MC_LCD_BLK_PIN },
    { MC_LCD_CS_PORT, MC_LCD_CS_PIN }, { MC_LCD_RS_PORT, MC_LCD_RS_PIN }, { MC_LCD_RES_PORT, MC_LCD_RES_PIN },
    { MC_TOUCH_CS_PORT, MC_TOUCH_CS_PIN }, { MC_SD_CS_PORT, MC_SD_CS_PIN },
    { MC_FL_CS_PORT, MC_FL_CS_PIN }, { MC_CS_WIFI_PORT, MC_CS_WIFI_PIN },
    { MC_KEY_START_PORT, MC_KEY_START_PIN }, { MC_KEY_STOP_PORT, MC_KEY_STOP_PIN },
    { MC_ENC_BTN_PORT, MC_ENC_BTN_PIN }, { MC_ENC_A_PORT, MC_ENC_A_PIN }, { MC_ENC_B_PORT, MC_ENC_B_PIN },
    { MC_X_LIMIT_MIN_PORT, MC_X_LIMIT_MIN_PIN }, { MC_Y_LIMIT_MIN_PORT, MC_Y_LIMIT_MIN_PIN },
    { MC_Z_LIMIT_MIN_PORT, MC_Z_LIMIT_MIN_PIN },
    { MC_FILAMENT_SENSOR_PORT, MC_FILAMENT_SENSOR_PIN },
    { MC_SD_DET_PORT, MC_SD_DET_PIN }, { MC_TOUCH_IRQ_PORT, MC_TOUCH_IRQ_PIN },
};

constexpr unsigned kPinCount = sizeof(kPins) / sizeof(kPins[0]);
static_assert(kPinCount == static_cast<unsigned>(PinId::Count),
              "تعداد kPins باید با PinId::Count برابر باشد");

inline bool valid(PinId p) {
    return static_cast<unsigned>(p) < kPinCount;
}

inline const PinDef& def(PinId p) {
    return kPins[static_cast<unsigned>(p)];
}

// Is pin currently in output mode? (MODER equals 01)
inline bool is_output(const PinDef& d) {
    const unsigned index = static_cast<unsigned>(__builtin_ctz(d.pin));
    return ((d.port->MODER >> (index * 2U)) & 0x3U) == 0x1U;
}

}  // namespace

void mc_gpio_set_mode(PinId pin, PinMode mode) {
    if (!valid(pin)) { return; }
    const PinDef& d = def(pin);
    GPIO_InitTypeDef init = {};
    init.Pin   = d.pin;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    switch (mode) {
        case PinMode::Output:        init.Mode = GPIO_MODE_OUTPUT_PP; init.Pull = GPIO_NOPULL;   break;
        case PinMode::Input:         init.Mode = GPIO_MODE_INPUT;     init.Pull = GPIO_NOPULL;   break;
        case PinMode::InputPullUp:   init.Mode = GPIO_MODE_INPUT;     init.Pull = GPIO_PULLUP;   break;
        case PinMode::InputPullDown: init.Mode = GPIO_MODE_INPUT;     init.Pull = GPIO_PULLDOWN; break;
    }
    // HAL_GPIO_Init does not change ODR value, so previous level is preserved.
    HAL_GPIO_Init(d.port, &init);
}

void mc_gpio_write(PinId pin, bool high) {
    if (!valid(pin)) { return; }
    const PinDef& d = def(pin);
    if (!is_output(d)) { return; }  // Safety: do not write to input
    HAL_GPIO_WritePin(d.port, d.pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool mc_gpio_read(PinId pin) {
    if (!valid(pin)) { return false; }
    const PinDef& d = def(pin);
    return HAL_GPIO_ReadPin(d.port, d.pin) == GPIO_PIN_SET;
}

void mc_gpio_toggle(PinId pin) {
    if (!valid(pin)) { return; }
    const PinDef& d = def(pin);
    if (!is_output(d)) { return; }
    HAL_GPIO_TogglePin(d.port, d.pin);
}

bool mc_gpio_selftest() {
    // 1) Each table row must have a valid port and exactly one pin bit
    for (unsigned i = 0; i < kPinCount; ++i) {
        const PinDef& d = kPins[i];
        if (d.port == nullptr) { return false; }
        if (d.pin == 0U || (d.pin & (d.pin - 1U)) != 0U) { return false; }
    }
    // 2) No two pins can share the same port and pin
    for (unsigned i = 0; i < kPinCount; ++i) {
        for (unsigned j = i + 1U; j < kPinCount; ++j) {
            if (kPins[i].port == kPins[j].port && kPins[i].pin == kPins[j].pin) { return false; }
        }
    }
    // 3) Read and write on a safe output (LCD backlight; turned OFF again at the end)
    mc_gpio_write(PinId::LcdBlk, true);
    if (!mc_gpio_read(PinId::LcdBlk)) { mc_gpio_write(PinId::LcdBlk, false); return false; }
    mc_gpio_write(PinId::LcdBlk, false);
    if (mc_gpio_read(PinId::LcdBlk)) { return false; }
    // 4) Guard: Writing to an input pin (START key) must not change its mode
    mc_gpio_write(PinId::KeyStart, false);
    if (is_output(def(PinId::KeyStart))) { return false; }
    // 5) Invalid index must not cause error
    if (mc_gpio_read(PinId::Count)) { return false; }
    return true;
}

}  // namespace mc

extern "C" int mc_gpio_selftest_c(void) {
    mc_gpio_selftest_ok = mc::mc_gpio_selftest() ? 1 : 0;
    return mc_gpio_selftest_ok;
}

extern "C" void mc_gpio_debug_poll_c(void) {
    mc_dbg_key_start = mc::mc_gpio_read(mc::PinId::KeyStart) ? 1 : 0;
    mc_dbg_key_stop  = mc::mc_gpio_read(mc::PinId::KeyStop)  ? 1 : 0;
    mc_dbg_enc_btn   = mc::mc_gpio_read(mc::PinId::EncBtn)   ? 1 : 0;
}
