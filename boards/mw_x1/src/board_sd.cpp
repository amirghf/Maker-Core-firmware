// پیاده‌سازی درایور کارت SD روی SPI3 برای برد MW-X1 (بند ۱۲.۱).
// فقط پوشه boards مجاز به include کردن هدرهای ST است.
#include "hal_sd.h"
#include "hal_gpio.h"
#include "hal_time.h"
#include "pins.h"
#include "spi.h"   // hspi3 که CubeMX ساخته
#include "../config/mc_config.h"
#include "log.h"
#include "integer.h"  // FatFs types BYTE, DWORD, etc.
#include "diskio.h"

// متغیرهای دیباگ؛ در CubeIDE با Live Expressions دیده می‌شوند (بند ۱۲.۱).
extern "C" {
volatile uint32_t mc_dbg_505_sd_det_raw     = 0;  // خواندنی: سطح خام PD12 (0 یا 1)
volatile uint32_t mc_dbg_506_sd_state       = 0;  // خواندنی: 0 کارت نیست، 1 در حال راه‌اندازی، 2 آماده، 3 خطا
volatile uint32_t mc_dbg_507_sd_type        = 0;  // خواندنی: 0 هیچ، 1 SDSC، 2 SDHC یا SDXC
volatile uint32_t mc_dbg_508_sd_sectors     = 0;  // خواندنی: تعداد سکتورها
volatile uint32_t mc_dbg_509_sd_err         = 0;  // خواندنی: کد آخرین خطا (0 هیچ، 1 CMD0، 2 CMD8، 3 ACMD41، 4 CMD58، 5 CMD9، 6 خواندن، 7 نوشتن، 8 تایم‌اوت)
volatile uint32_t mc_dbg_510_sd_req         = 0;  // نوشتنی: 1 = راه‌اندازی دوباره، 2 = خواندن سکتور آزمایشی
volatile uint32_t mc_dbg_511_sd_test_sector = 0;  // نوشتنی: شماره سکتور آزمایشی
volatile uint32_t mc_dbg_512_sd_test_b510   = 0;  // خواندنی: دو بایت آخر سکتور خوانده‌شده (بایت 510 و 511 به‌صورت 16 بیتی)
volatile uint32_t mc_dbg_513_sd_read_cnt   = 0;  // خواندنی: تعداد خواندن‌های موفق
volatile uint32_t mc_dbg_514_sd_read_fail   = 0;  // خواندنی: تعداد خواندن‌های ناموفق
}

namespace mc {
namespace {

enum class SdState : uint8_t {
    NotPresent  = 0,
    Init_Power  = 1,
    Init_CMD0   = 2,
    Init_CMD8   = 3,
    Init_ACMD41 = 4,
    Init_CMD58  = 5,
    Init_CMD9   = 6,
    Ready       = 7,
    Error       = 8
};

SdState  g_state         = SdState::NotPresent;
bool     g_card_debounced = false;
uint32_t g_debounce_timer = 0;
uint32_t g_last_debounce_ms = 0;
uint32_t g_init_timer    = 0;
bool     g_is_v2         = false;
bool     g_sdhc          = false;

uint8_t sd_spi_txrx(uint8_t tx) {
    uint8_t rx = 0xFF;
    (void)HAL_SPI_TransmitReceive(&hspi3, &tx, &rx, 1U, 10U);
    return rx;
}

void sd_cs_select() {
    mc_gpio_write(PinId::SdCs, false);
}

void sd_cs_deselect() {
    mc_gpio_write(PinId::SdCs, true);
    (void)sd_spi_txrx(0xFFU);  // بایت اضافی 0xFF برای آزاد شدن MISO
}

uint8_t sd_send_cmd(uint8_t cmd, uint32_t arg, uint8_t crc) {
    sd_cs_select();
    (void)sd_spi_txrx(static_cast<uint8_t>(cmd | 0x40U));
    (void)sd_spi_txrx(static_cast<uint8_t>(arg >> 24U));
    (void)sd_spi_txrx(static_cast<uint8_t>(arg >> 16U));
    (void)sd_spi_txrx(static_cast<uint8_t>(arg >> 8U));
    (void)sd_spi_txrx(static_cast<uint8_t>(arg));
    (void)sd_spi_txrx(crc);

    uint8_t r1 = 0xFFU;
    for (int i = 0; i < 10; ++i) {
        r1 = sd_spi_txrx(0xFFU);
        if ((r1 & 0x80U) == 0U) { break; }
    }
    return r1;
}

}  // namespace

bool mc_sd_hw_card_present() {
    const bool raw = mc_gpio_read(PinId::SdDet);
    const bool active_high = (MC_SD_DET_ACTIVE_LEVEL != 0);
    return (raw == active_high);
}

void mc_sd_hw_init() {
    mc_gpio_set_mode(PinId::SdCs, PinMode::Output);
    mc_gpio_write(PinId::SdCs, true);
    mc_gpio_set_mode(PinId::SdDet, PinMode::InputPullUp);

    g_state = SdState::NotPresent;
    g_card_debounced = false;
    g_debounce_timer = 0U;
    g_last_debounce_ms = mc_millis();
    mc_dbg_505_sd_det_raw = mc_gpio_read(PinId::SdDet) ? 1U : 0U;
    mc_dbg_506_sd_state   = 0U;
    mc_dbg_507_sd_type    = 0U;
    mc_dbg_508_sd_sectors = 0U;
    mc_dbg_509_sd_err     = 0U;
}

void mc_sd_hw_reinit() {
    if (g_card_debounced) {
        g_state = SdState::Init_Power;
        mc_dbg_506_sd_state = 1U;
        mc_dbg_509_sd_err   = 0U;
    }
}

bool mc_sd_hw_ready() {
    return (g_state == SdState::Ready);
}

uint8_t mc_sd_hw_type() {
    return static_cast<uint8_t>(mc_dbg_507_sd_type);
}

uint32_t mc_sd_hw_sector_count() {
    return static_cast<uint32_t>(mc_dbg_508_sd_sectors);
}

bool mc_sd_hw_read(uint32_t sector, uint8_t* buf, uint32_t count) {
    if ((buf == nullptr) || (count == 0U) || (!mc_sd_hw_ready())) {
        return false;
    }
    for (uint32_t i = 0U; i < count; ++i) {
        const uint32_t target_sec = sector + i;
        const uint32_t arg = g_sdhc ? target_sec : (target_sec * 512U);
        const uint8_t r1 = sd_send_cmd(17U, arg, 0x01U);
        if (r1 != 0x00U) {
            sd_cs_deselect();
            mc_dbg_509_sd_err = 6U;
            return false;
        }
        const uint32_t t0 = mc_millis();
        bool ok = false;
        while (!mc_time_elapsed_ms(t0, MC_SD_READ_TIMEOUT_MS)) {
            const uint8_t b = sd_spi_txrx(0xFFU);
            if (b == 0xFEU) {
                ok = true;
                break;
            }
        }
        if (!ok) {
            sd_cs_deselect();
            mc_dbg_509_sd_err = 8U;
            return false;
        }
        uint8_t* sec_buf = buf + (i * 512U);
        for (uint16_t j = 0U; j < 512U; ++j) {
            sec_buf[j] = sd_spi_txrx(0xFFU);
        }
        (void)sd_spi_txrx(0xFFU);
        (void)sd_spi_txrx(0xFFU);
        sd_cs_deselect();
    }
    return true;
}

bool mc_sd_hw_write(uint32_t sector, const uint8_t* buf, uint32_t count) {
    if ((buf == nullptr) || (count == 0U) || (!mc_sd_hw_ready())) {
        return false;
    }
    for (uint32_t i = 0U; i < count; ++i) {
        const uint32_t target_sec = sector + i;
        const uint32_t arg = g_sdhc ? target_sec : (target_sec * 512U);
        const uint8_t r1 = sd_send_cmd(24U, arg, 0x01U);
        if (r1 != 0x00U) {
            sd_cs_deselect();
            mc_dbg_509_sd_err = 7U;
            return false;
        }
        (void)sd_spi_txrx(0xFEU);
        const uint8_t* sec_buf = buf + (i * 512U);
        for (uint16_t j = 0U; j < 512U; ++j) {
            (void)sd_spi_txrx(sec_buf[j]);
        }
        (void)sd_spi_txrx(0xFFU);
        (void)sd_spi_txrx(0xFFU);
        const uint8_t resp = sd_spi_txrx(0xFFU);
        if ((resp & 0x1FU) != 0x05U) {
            sd_cs_deselect();
            mc_dbg_509_sd_err = 7U;
            return false;
        }
        const uint32_t t0 = mc_millis();
        bool ok = false;
        while (!mc_time_elapsed_ms(t0, MC_SD_WRITE_TIMEOUT_MS)) {
            const uint8_t b = sd_spi_txrx(0xFFU);
            if (b != 0x00U) {
                ok = true;
                break;
            }
        }
        sd_cs_deselect();
        if (!ok) {
            mc_dbg_509_sd_err = 8U;
            return false;
        }
    }
    return true;
}

void mc_sd_hw_poll() {
    const bool raw_pin = mc_gpio_read(PinId::SdDet);
    mc_dbg_505_sd_det_raw = raw_pin ? 1U : 0U;
    const bool present = mc_sd_hw_card_present();

    if (present != g_card_debounced) {
        if (mc_time_elapsed_ms(g_last_debounce_ms, MC_SD_POLL_MS)) {
            g_debounce_timer += MC_SD_POLL_MS;
            g_last_debounce_ms = mc_millis();
        }
        if (g_debounce_timer >= MC_SD_DET_DEBOUNCE_MS) {
            g_card_debounced = present;
            g_debounce_timer = 0U;
            if (g_card_debounced) {
                g_state = SdState::Init_Power;
                mc_dbg_506_sd_state = 1U;
                mc_dbg_509_sd_err   = 0U;
            } else {
                g_state = SdState::NotPresent;
                mc_dbg_506_sd_state = 0U;
                mc_dbg_507_sd_type  = 0U;
                mc_dbg_508_sd_sectors = 0U;
            }
        }
    } else {
        g_debounce_timer = 0U;
        g_last_debounce_ms = mc_millis();
    }

    // دیباگ: درخواست تست خواندن یا راه‌اندازی مجدد
    if (mc_dbg_510_sd_req == 1U) {
        mc_dbg_510_sd_req = 0U;
        if (g_card_debounced) {
            g_state = SdState::Init_Power;
            mc_dbg_506_sd_state = 1U;
            mc_dbg_509_sd_err   = 0U;
        }
    } else if (mc_dbg_510_sd_req == 2U) {
        mc_dbg_510_sd_req = 0U;
        uint8_t test_buf[512];
        if (mc_sd_hw_read(mc_dbg_511_sd_test_sector, test_buf, 1U)) {
            mc_dbg_512_sd_test_b510 = static_cast<uint32_t>(test_buf[510]) | (static_cast<uint32_t>(test_buf[511]) << 8U);
            mc_dbg_513_sd_read_cnt  = mc_dbg_513_sd_read_cnt + 1U;
        } else {
            mc_dbg_514_sd_read_fail = mc_dbg_514_sd_read_fail + 1U;
        }
    } else if (mc_dbg_510_sd_req != 0U) {
        mc_dbg_510_sd_req = 0U;
    }

    // ماشین حالت راه‌اندازی بدون انتظار طولانی (هر دور poll یک مرحله)
    switch (g_state) {
        case SdState::NotPresent:
        case SdState::Ready:
        case SdState::Error:
            break;

        case SdState::Init_Power: {
            hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128;
            (void)HAL_SPI_Init(&hspi3);
            mc_gpio_write(PinId::SdCs, true);
            for (int i = 0; i < 10; ++i) {
                (void)sd_spi_txrx(0xFFU);
            }
            g_init_timer = mc_millis();
            g_state = SdState::Init_CMD0;
            break;
        }

        case SdState::Init_CMD0: {
            const uint8_t r1 = sd_send_cmd(0U, 0U, 0x95U);
            sd_cs_deselect();
            if (r1 == 0x01U) {
                g_state = SdState::Init_CMD8;
            } else if (mc_time_elapsed_ms(g_init_timer, MC_SD_INIT_TIMEOUT_MS)) {
                mc_dbg_509_sd_err   = 1U;  // CMD0 ناموفق بود
                g_state             = SdState::Error;
                mc_dbg_506_sd_state = 3U;
            }
            break;
        }

        case SdState::Init_CMD8: {
            const uint8_t r1 = sd_send_cmd(8U, 0x000001AAU, 0x87U);
            uint8_t r7[4];
            for (int i = 0; i < 4; ++i) { r7[i] = sd_spi_txrx(0xFFU); }
            sd_cs_deselect();

            if ((r1 == 0x01U) && (r7[3] == 0xAAU)) {
                g_is_v2 = true;
                g_state = SdState::Init_ACMD41;
            } else if ((r1 & 0x04U) != 0U) {
                g_is_v2 = false;
                g_state = SdState::Init_ACMD41;
            } else if (mc_time_elapsed_ms(g_init_timer, MC_SD_INIT_TIMEOUT_MS)) {
                mc_dbg_509_sd_err   = 2U;  // خطای CMD8
                g_state             = SdState::Error;
                mc_dbg_506_sd_state = 3U;
            }
            break;
        }

        case SdState::Init_ACMD41: {
            (void)sd_send_cmd(55U, 0U, 0x01U);
            sd_cs_deselect();
            const uint32_t arg = g_is_v2 ? 0x40000000U : 0U;
            const uint8_t r1 = sd_send_cmd(41U, arg, 0x01U);
            sd_cs_deselect();

            if (r1 == 0x00U) {
                if (g_is_v2) {
                    g_state = SdState::Init_CMD58;
                } else {
                    g_sdhc              = false;
                    mc_dbg_507_sd_type  = 1U;  // کارت استاندارد SDSC
                    (void)sd_send_cmd(16U, 512U, 0x01U);
                    sd_cs_deselect();
                    g_state = SdState::Init_CMD9;
                }
            } else if (mc_time_elapsed_ms(g_init_timer, MC_SD_INIT_TIMEOUT_MS)) {
                mc_dbg_509_sd_err   = 3U;  // اتمام مهلت ACMD41
                g_state             = SdState::Error;
                mc_dbg_506_sd_state = 3U;
            }
            break;
        }

        case SdState::Init_CMD58: {
            const uint8_t r1 = sd_send_cmd(58U, 0U, 0x01U);
            uint8_t ocr[4];
            for (int i = 0; i < 4; ++i) { ocr[i] = sd_spi_txrx(0xFFU); }
            sd_cs_deselect();

            if (r1 == 0x00U) {
                if ((ocr[0] & 0x40U) != 0U) {
                    g_sdhc              = true;
                    mc_dbg_507_sd_type  = 2U;  // کارت SDHC/SDXC
                } else {
                    g_sdhc              = false;
                    mc_dbg_507_sd_type  = 1U;  // کارت SDSC
                    (void)sd_send_cmd(16U, 512U, 0x01U);
                    sd_cs_deselect();
                }
                g_state = SdState::Init_CMD9;
            } else {
                mc_dbg_509_sd_err   = 4U;  // خطای CMD58
                g_state             = SdState::Error;
                mc_dbg_506_sd_state = 3U;
            }
            break;
        }

        case SdState::Init_CMD9: {
            const uint8_t r1 = sd_send_cmd(9U, 0U, 0x01U);
            if (r1 == 0x00U) {
                uint8_t token = 0xFFU;
                for (int i = 0; i < 100; ++i) {
                    token = sd_spi_txrx(0xFFU);
                    if (token == 0xFEU) { break; }
                }
                if (token == 0xFEU) {
                    uint8_t csd[16];
                    for (int i = 0; i < 16; ++i) { csd[i] = sd_spi_txrx(0xFFU); }
                    (void)sd_spi_txrx(0xFFU);
                    (void)sd_spi_txrx(0xFFU);
                    sd_cs_deselect();

                    if ((csd[0] >> 6U) == 1U) {
                        const uint32_t c_size = (static_cast<uint32_t>(csd[7] & 0x3FU) << 16U) |
                                                (static_cast<uint32_t>(csd[8]) << 8U) |
                                                static_cast<uint32_t>(csd[9]);
                        mc_dbg_508_sd_sectors = (c_size + 1U) * 1024U;
                    } else {
                        const uint32_t c_size = ((static_cast<uint32_t>(csd[6] & 0x03U) << 10U) |
                                                 (static_cast<uint32_t>(csd[7]) << 2U) |
                                                 (static_cast<uint32_t>(csd[8] >> 6U))) & 0x0FFFU;
                        const uint32_t c_size_mult = ((static_cast<uint32_t>(csd[9] & 0x03U) << 1U) |
                                                      (static_cast<uint32_t>(csd[10] >> 7U))) & 0x07U;
                        const uint32_t read_bl_len = csd[5] & 0x0FU;
                        const uint32_t block_len = 1U << read_bl_len;
                        const uint32_t mult = 1U << (c_size_mult + 2U);
                        mc_dbg_508_sd_sectors = ((c_size + 1U) * mult * block_len) / 512U;
                    }

                    // تغییر سرعت SPI به MC_SD_FAST_PRESCALER (8 = SPI_BAUDRATEPRESCALER_8)
                    hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
                    (void)HAL_SPI_Init(&hspi3);

                    g_state             = SdState::Ready;
                    mc_dbg_506_sd_state = 2U;  // آماده
                    mc_dbg_509_sd_err   = 0U;
                    mc_log(LogLevel::Info, "SD card ready");
                } else {
                    sd_cs_deselect();
                    mc_dbg_509_sd_err   = 5U;  // خطای توکن CMD9
                    g_state             = SdState::Error;
                    mc_dbg_506_sd_state = 3U;
                }
            } else {
                sd_cs_deselect();
                mc_dbg_509_sd_err   = 5U;  // خطای CMD9
                g_state             = SdState::Error;
                mc_dbg_506_sd_state = 3U;
            }
            break;
        }
    }
}

}  // namespace mc

// توابع پل برای lfatfs / user_diskio.c
extern "C" {

DSTATUS mc_sd_c_status(BYTE pdrv) {
    (void)pdrv;
    return mc::mc_sd_hw_ready() ? 0 : STA_NOINIT;
}

DSTATUS mc_sd_c_init(BYTE pdrv) {
    (void)pdrv;
    return mc::mc_sd_hw_ready() ? 0 : STA_NOINIT;
}

DRESULT mc_sd_c_read(BYTE pdrv, BYTE* buff, DWORD sector, UINT count) {
    (void)pdrv;
    if (!mc::mc_sd_hw_ready()) { return RES_NOTRDY; }
    return mc::mc_sd_hw_read(sector, buff, count) ? RES_OK : RES_ERROR;
}

DRESULT mc_sd_c_write(BYTE pdrv, const BYTE* buff, DWORD sector, UINT count) {
    (void)pdrv;
    if (!mc::mc_sd_hw_ready()) { return RES_NOTRDY; }
    return mc::mc_sd_hw_write(sector, buff, count) ? RES_OK : RES_ERROR;
}

DRESULT mc_sd_c_ioctl(BYTE pdrv, BYTE cmd, void* buff) {
    (void)pdrv;
    if (!mc::mc_sd_hw_ready()) { return RES_NOTRDY; }
    switch (cmd) {
        case CTRL_SYNC:
            return RES_OK;
        case GET_SECTOR_COUNT:
            if (buff == nullptr) { return RES_PARERR; }
            *static_cast<DWORD*>(buff) = mc::mc_sd_hw_sector_count();
            return RES_OK;
        case GET_SECTOR_SIZE:
            if (buff == nullptr) { return RES_PARERR; }
            *static_cast<WORD*>(buff) = 512U;
            return RES_OK;
        case GET_BLOCK_SIZE:
            if (buff == nullptr) { return RES_PARERR; }
            *static_cast<DWORD*>(buff) = 1U;
            return RES_OK;
        default:
            return RES_PARERR;
    }
}

}
