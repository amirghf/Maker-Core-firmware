// پیاده‌سازی لایه سیستم‌فایل FatFs برای برد MW-X1 (بند ۱۲.۲، ۱۲.۴).
// فقط پوشه boards مجاز به include کردن هدرهای ST و FatFs است.
#include "hal_fs.h"
#include "hal_sd.h"
#include "hal_time.h"
#include "../config/mc_config.h"
#include "ff.h"
#include "fatfs.h"
#include "log.h"
#include "usb_host.h"

extern "C" ApplicationTypeDef Appli_state;  // وضعیت میزبان USB (تعریف در usb_host.c)

// متغیرهای دیباگ؛ در CubeIDE با Live Expressions دیده می‌شوند (بند ۱۲.۲ و ۱۲.۴).
extern "C" {
volatile uint32_t mc_dbg_515_fs_mount_res = 0;  // خواندنی: FRESULT آخرین مانت (0 = OK)
volatile uint32_t mc_dbg_516_fs_mounted   = 0;  // خواندنی: 1 = SD مانت است
volatile uint32_t mc_dbg_517_fs_file_cnt  = 0;  // خواندنی: تعداد ورودی‌های آخرین فهرست
volatile uint32_t mc_dbg_518_fs_req       = 0;  // نوشتنی: 1 مانت SD، 2 آزادسازی SD، 3 فهرست‌گیری، 4 تست نوشتن؛ خودکار 0 می‌شود
volatile uint32_t mc_dbg_519_fs_write_res = 0;  // خواندنی: نتیجه تست نوشتن (0 هنوز نشده، 1 موفق، 2 باز نشد، 3 نوشتن ناموفق، 4 مقایسه ناموفق)
volatile uint32_t mc_dbg_520_fs_free_mb   = 0;  // خواندنی: فضای خالی SD به مگابایت
volatile uint32_t mc_dbg_521_fs_fail_b510 = 0;  // خواندنی: بایت‌های 510 و 511 سکتور 0 در آخرین مانت ناموفق (0xAA55 یعنی سکتور شبیه کارت فرمت‌شده است؛ 0xFFFFFFFF یعنی خواندن سکتور 0 ناموفق بود) (بند ۱۲.۲)
volatile uint32_t mc_dbg_522_fs_fail_cnt  = 0;  // خواندنی: تعداد مانت‌های ناموفق پشت‌سرهم (با مانت موفق یا جدا شدن کارت یا M21 صفر می‌شود) (بند ۱۲.۲)
volatile uint32_t mc_dbg_556_usbfs_app_state  = 0;  // خواندنی: 0 بیکار، 1 وصل شده، 2 آماده، 3 جدا شده
volatile uint32_t mc_dbg_557_usbfs_mounted    = 0;  // خواندنی: 1 = فلش مانت است
volatile uint32_t mc_dbg_558_usbfs_mount_res  = 0;  // خواندنی: FRESULT آخرین مانت فلش
volatile uint32_t mc_dbg_559_usbfs_mount_cnt  = 0;  // خواندنی: تعداد مانت‌های موفق
volatile uint32_t mc_dbg_560_usbfs_remove_cnt = 0;  // خواندنی: تعداد ان‌مانت به‌خاطر جدا شدن
volatile uint32_t mc_dbg_561_usbfs_fail_cnt   = 0;  // خواندنی: تعداد مانت‌های ناموفق پشت‌سرهم
}

namespace mc {
namespace {

FATFS g_sd_fatfs;
FATFS g_usb_fatfs;
DIR   g_dir_obj;
FIL   g_file_obj;
FIL   g_print_file;
bool  g_sd_mounted      = false;
bool  g_usb_mounted     = false;
bool  g_dir_open        = false;
bool  g_user_released   = false;  // پرچم آزادسازی دستی کارت با M22 (بند ۱۲.۲)
bool  g_print_file_open = false;  // پرچم باز بودن فایل چاپ (بند ۱۲.۳)

FsVolume g_print_vol = FsVolume::Sd;  // فایل چاپ باز روی کدام درایو است
FsVolume g_dir_vol   = FsVolume::Sd;  // فهرست باز روی کدام درایو است
uint8_t  g_usb_fail_cnt       = 0U;
uint32_t g_usb_retry_start_ms = 0U;

uint8_t  g_mount_fail_cnt       = 0U;
bool     g_mount_wait           = false;
bool     g_mount_gave_up        = false;
uint32_t g_mount_retry_start_ms = 0U;
uint8_t  g_diag_sector[512];

const char* get_volume_path(FsVolume v) {
    return (v == FsVolume::Sd) ? USERPath : USBHPath;
}

}  // namespace

void mc_fs_mount_reset_retry() {
    g_mount_fail_cnt = 0U;
    g_mount_wait = false;
    g_mount_gave_up = false;
    mc_dbg_522_fs_fail_cnt = 0U;
}

bool mc_fs_mount(FsVolume v) {
    if (v == FsVolume::Sd) {
        g_user_released = false;  // مانت صریح (M21 یا دیباگ) پرچم آزادسازی دستی را پاک می‌کند
        if (!mc_sd_hw_ready()) {
            mc_dbg_515_fs_mount_res = static_cast<uint32_t>(FR_NOT_READY);
            return false;
        }
        FRESULT res = f_mount(&g_sd_fatfs, USERPath, 1U);
        mc_dbg_515_fs_mount_res = static_cast<uint32_t>(res);
        if (res == FR_OK) {
            g_sd_mounted = true;
            mc_dbg_516_fs_mounted = 1U;
            g_mount_fail_cnt = 0U;
            g_mount_wait = false;
            g_mount_gave_up = false;
            mc_dbg_522_fs_fail_cnt = 0U;
            mc_log(LogLevel::Info, "SD mounted");
            return true;
        } else {
            g_sd_mounted = false;
            mc_dbg_516_fs_mounted = 0U;
            if (g_mount_fail_cnt < 255U) {
                g_mount_fail_cnt++;
            }
            mc_dbg_522_fs_fail_cnt = g_mount_fail_cnt;
            if (mc_sd_hw_ready()) {
                if (mc_sd_hw_read(0U, g_diag_sector, 1U)) {
                    mc_dbg_521_fs_fail_b510 = static_cast<uint32_t>(g_diag_sector[510]) |
                                              (static_cast<uint32_t>(g_diag_sector[511]) << 8U);
                } else {
                    mc_dbg_521_fs_fail_b510 = 0xFFFFFFFFU;
                }
            }
            mc_log_value(LogLevel::Error, "SD mount failed res", static_cast<uint32_t>(res));
            return false;
        }
    } else {
        if (Appli_state != APPLICATION_READY) {
            mc_dbg_558_usbfs_mount_res = static_cast<uint32_t>(FR_NOT_READY);
            return false;
        }
        FRESULT res = f_mount(&g_usb_fatfs, USBHPath, 1U);
        mc_dbg_558_usbfs_mount_res = static_cast<uint32_t>(res);
        if (res == FR_OK) {
            g_usb_mounted = true;
            g_usb_fail_cnt = 0U;
            mc_dbg_557_usbfs_mounted = 1U;
            mc_dbg_561_usbfs_fail_cnt = 0U;
            mc_dbg_559_usbfs_mount_cnt = mc_dbg_559_usbfs_mount_cnt + 1U;
            mc_log(LogLevel::Info, "USB mounted");
            return true;
        }
        g_usb_mounted = false;
        mc_dbg_557_usbfs_mounted = 0U;
        if (g_usb_fail_cnt < 255U) { g_usb_fail_cnt++; }
        mc_dbg_561_usbfs_fail_cnt = g_usb_fail_cnt;
        mc_log_value(LogLevel::Error, "USB mount failed res", static_cast<uint32_t>(res));
        return false;
    }
}

void mc_fs_unmount(FsVolume v) {
    if (v == FsVolume::Sd) {
        if (g_print_file_open && (g_print_vol == v)) { mc_fs_file_close(); }
        if (g_dir_open && (g_dir_vol == v)) { mc_fs_dir_close(); }
        (void)f_mount(nullptr, USERPath, 0U);
        g_sd_mounted = false;
        mc_dbg_516_fs_mounted = 0U;
        mc_log(LogLevel::Info, "SD unmounted");
    } else {
        if (g_print_file_open && (g_print_vol == v)) { mc_fs_file_close(); }
        if (g_dir_open && (g_dir_vol == v)) { mc_fs_dir_close(); }
        (void)f_mount(nullptr, USBHPath, 0U);
        g_usb_mounted = false;
        mc_dbg_557_usbfs_mounted = 0U;
        mc_log(LogLevel::Info, "USB unmounted");
    }
}

void mc_fs_user_release(FsVolume v) {
    if (v == FsVolume::Sd) {
        g_user_released = true;  // علامت‌گذاری آزادسازی توسط کاربر (M22)
    }
    mc_fs_unmount(v);
}

bool mc_fs_is_mounted(FsVolume v) {
    if (v == FsVolume::Sd) {
        return g_sd_mounted;
    }
    return g_usb_mounted;
}

bool mc_fs_media_present(FsVolume v) {
    if (v == FsVolume::Sd) {
        return mc_sd_hw_card_present();
    }
    return (Appli_state == APPLICATION_START) || (Appli_state == APPLICATION_READY);
}

bool mc_fs_mount_failed(FsVolume v) {
    if (v == FsVolume::Sd) {
        return mc_sd_hw_card_present() && !g_sd_mounted && (g_mount_gave_up || (g_mount_fail_cnt >= MC_SD_MOUNT_MAX_RETRY));
    }
    return (Appli_state == APPLICATION_READY) && !g_usb_mounted &&
           (g_usb_fail_cnt >= MC_USB_MOUNT_MAX_RETRY);
}

bool mc_fs_dir_open(FsVolume v) {
    if (g_dir_open) { mc_fs_dir_close(); }
    const char* path = get_volume_path(v);
    if ((path == nullptr) || (path[0] == '\0')) { return false; }
    FRESULT res = f_opendir(&g_dir_obj, path);
    if (res == FR_OK) {
        g_dir_open = true;
        g_dir_vol  = v;
        mc_dbg_517_fs_file_cnt = 0U;  // شروع فهرست‌گیری: صفر کردن شمارنده
        return true;
    }
    g_dir_open = false;
    return false;
}

bool mc_fs_dir_next(char* name, uint16_t cap, uint32_t* size, bool* is_dir) {
    if ((!g_dir_open) || (name == nullptr) || (cap == 0U)) {
        return false;
    }
    FILINFO fno;
    FRESULT res = f_readdir(&g_dir_obj, &fno);
    if ((res != FR_OK) || (fno.fname[0] == '\0')) {
        mc_fs_dir_close();
        return false;
    }
    uint16_t i = 0U;
    while ((fno.fname[i] != '\0') && (i < (cap - 1U))) {
        name[i] = fno.fname[i];
        i++;
    }
    name[i] = '\0';

    if (size != nullptr) {
        *size = static_cast<uint32_t>(fno.fsize);
    }
    if (is_dir != nullptr) {
        *is_dir = ((fno.fattrib & AM_DIR) != 0U);
    }

    mc_dbg_517_fs_file_cnt = mc_dbg_517_fs_file_cnt + 1U;  // افزایش شمارنده ورودی‌ها
    return true;
}

void mc_fs_dir_close() {
    if (g_dir_open) {
        (void)f_closedir(&g_dir_obj);
        g_dir_open = false;
    }
}

bool mc_fs_test_write(FsVolume v) {
    const char* vpath = get_volume_path(v);
    if ((vpath == nullptr) || !mc_fs_is_mounted(v)) {
        mc_dbg_519_fs_write_res = 2U;  // باز کردن ناموفق بود
        return false;
    }
    char filepath[32];
    uint32_t len = 0U;
    while ((vpath[len] != '\0') && (len < 10U)) {
        filepath[len] = vpath[len];
        len++;
    }
    if ((len > 0U) && (filepath[len - 1U] != '/')) {
        filepath[len++] = '/';
    }
    const char* filename = "MCTEST.TXT";
    uint32_t fi = 0U;
    while ((filename[fi] != '\0') && (len < (sizeof(filepath) - 1U))) {
        filepath[len++] = filename[fi++];
    }
    filepath[len] = '\0';

    FRESULT res = f_open(&g_file_obj, filepath, FA_CREATE_ALWAYS | FA_WRITE | FA_READ);
    if (res != FR_OK) {
        mc_dbg_519_fs_write_res = 2U;  // باز کردن ناموفق بود
        return false;
    }
    const char test_data[16] = "MakerCore SD OK";
    UINT bw = 0U;
    res = f_write(&g_file_obj, test_data, 16U, &bw);
    if ((res != FR_OK) || (bw != 16U)) {
        (void)f_close(&g_file_obj);
        mc_dbg_519_fs_write_res = 3U;  // نوشتن ناموفق بود
        return false;
    }
    (void)f_lseek(&g_file_obj, 0U);
    char read_buf[16] = {0};
    UINT br = 0U;
    res = f_read(&g_file_obj, read_buf, 16U, &br);
    (void)f_close(&g_file_obj);
    if ((res != FR_OK) || (br != 16U)) {
        mc_dbg_519_fs_write_res = 3U;  // خواندن ناموفق بود
        return false;
    }
    for (int i = 0; i < 16; ++i) {
        if (read_buf[i] != test_data[i]) {
            mc_dbg_519_fs_write_res = 4U;  // مقایسه ناموفق بود
            return false;
        }
    }
    mc_dbg_519_fs_write_res = 1U;  // موفق
    return true;
}

uint32_t mc_fs_free_mb(FsVolume v) {
    if (!mc_fs_is_mounted(v)) { return 0U; }
    FATFS* fs_ptr = nullptr;
    DWORD fre_clust = 0;
    const char* path = get_volume_path(v);
    FRESULT res = f_getfree(path, &fre_clust, &fs_ptr);
    if ((res == FR_OK) && (fs_ptr != nullptr)) {
        const uint64_t fre_sec = static_cast<uint64_t>(fre_clust) * static_cast<uint64_t>(fs_ptr->csize);
        const uint32_t free_mb = static_cast<uint32_t>((fre_sec * 512ULL) / (1024ULL * 1024ULL));
        mc_dbg_520_fs_free_mb = free_mb;
        return free_mb;
    }
    return 0U;
}

bool mc_fs_file_open(FsVolume v, const char* name) {
    if ((name == nullptr) || (name[0] == '\0')) { return false; }
    if (g_print_file_open) { mc_fs_file_close(); }

    const char* vpath = get_volume_path(v);
    if ((vpath == nullptr) || !mc_fs_is_mounted(v)) { return false; }

    char path[128];
    if (name[0] == '/') {
        snprintf(path, sizeof(path), "%s%s", vpath, name);
    } else {
        snprintf(path, sizeof(path), "%s/%s", vpath, name);
    }

    FRESULT res = f_open(&g_print_file, path, FA_READ);
    if (res == FR_OK) {
        g_print_file_open = true;
        g_print_vol       = v;
        return true;
    }
    g_print_file_open = false;
    return false;
}

int32_t mc_fs_file_read(uint8_t* buf, uint16_t cap) {
    if (!g_print_file_open || (buf == nullptr) || (cap == 0U)) {
        return -1;
    }
    UINT br = 0U;
    FRESULT res = f_read(&g_print_file, buf, cap, &br);
    if (res != FR_OK) {
        return -1;
    }
    return static_cast<int32_t>(br);
}

bool mc_fs_file_seek(uint32_t pos) {
    if (!g_print_file_open) { return false; }
    FRESULT res = f_lseek(&g_print_file, pos);
    return (res == FR_OK);
}

uint32_t mc_fs_file_size() {
    if (!g_print_file_open) { return 0U; }
    return static_cast<uint32_t>(f_size(&g_print_file));
}

uint32_t mc_fs_file_pos() {
    if (!g_print_file_open) { return 0U; }
    return static_cast<uint32_t>(f_tell(&g_print_file));
}

bool mc_fs_file_is_open() {
    return g_print_file_open;
}

void mc_fs_file_close() {
    if (g_print_file_open) {
        (void)f_close(&g_print_file);
        g_print_file_open = false;
    }
}

void mc_fs_poll() {
    // مانت و ان‌مانت خودکار بر اساس وضعیت کارت SD (اگر M22 زده شده باشد مانت خودکار انجام نمی‌شود)
    if (mc_sd_hw_ready()) {
        if (!g_sd_mounted && !g_user_released && !g_mount_gave_up) {
            if (!g_mount_wait || mc_time_elapsed_ms(g_mount_retry_start_ms, MC_SD_MOUNT_RETRY_MS)) {
                if (!mc_fs_mount(FsVolume::Sd)) {
                    if (g_mount_fail_cnt >= MC_SD_MOUNT_MAX_RETRY) {
                        g_mount_gave_up = true;
                        mc_log(LogLevel::Info, "SD mount gave up");
                    } else {
                        g_mount_wait = true;
                        g_mount_retry_start_ms = mc_millis();
                        mc_sd_hw_reinit();
                    }
                }
            }
        }
    } else {
        if (!mc_sd_hw_card_present()) {
            g_user_released = false;
            mc_fs_mount_reset_retry();
        }
        if (g_sd_mounted) {
            mc_fs_unmount(FsVolume::Sd);
        }
    }

    // مانت و ان‌مانت خودکار فلش USB (بند ۱۲.۴)
    mc_dbg_556_usbfs_app_state = static_cast<uint32_t>(Appli_state);
    if (Appli_state == APPLICATION_READY) {
        if (!g_usb_mounted && (g_usb_fail_cnt < MC_USB_MOUNT_MAX_RETRY) &&
            ((g_usb_fail_cnt == 0U) ||
             mc_time_elapsed_ms(g_usb_retry_start_ms, MC_USB_MOUNT_RETRY_MS))) {
            if (!mc_fs_mount(FsVolume::Usb)) {
                g_usb_retry_start_ms = mc_millis();
            }
        }
    } else {
        g_usb_fail_cnt = 0U;
        mc_dbg_561_usbfs_fail_cnt = 0U;
        if (g_usb_mounted) {
            mc_dbg_560_usbfs_remove_cnt = mc_dbg_560_usbfs_remove_cnt + 1U;
            mc_fs_unmount(FsVolume::Usb);
        }
    }

    // درخواست‌های دیباگ
    if (mc_dbg_518_fs_req == 1U) {
        mc_dbg_518_fs_req = 0U;
        mc_fs_mount_reset_retry();
        (void)mc_fs_mount(FsVolume::Sd);
    } else if (mc_dbg_518_fs_req == 2U) {
        mc_dbg_518_fs_req = 0U;
        mc_fs_user_release(FsVolume::Sd);
    } else if (mc_dbg_518_fs_req == 3U) {
        mc_dbg_518_fs_req = 0U;
        if (mc_fs_dir_open(FsVolume::Sd)) {
            char name[64];
            uint32_t size = 0U;
            bool is_dir = false;
            while (mc_fs_dir_next(name, sizeof(name), &size, &is_dir)) {
                // mc_fs_dir_next به طور خودکار mc_dbg_517_fs_file_cnt را یکی زیاد می‌کند
            }
        }
    } else if (mc_dbg_518_fs_req == 4U) {
        mc_dbg_518_fs_req = 0U;
        (void)mc_fs_test_write(FsVolume::Sd);
    } else if (mc_dbg_518_fs_req != 0U) {
        mc_dbg_518_fs_req = 0U;
    }

    if (g_sd_mounted) {
        (void)mc_fs_free_mb(FsVolume::Sd);
    }
}

}  // namespace mc
