#pragma once
// رابط مستقل از سیستم‌فایل (FatFs). هیچ هدر ST یا ff.h اینجا include نمی‌شود.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

enum class FsVolume : uint8_t {
    Sd  = 0,
    Usb = 1
};

// راه‌اندازی و مانت درایو (SD یا USB). true = موفق.
bool mc_fs_mount(FsVolume v);

// آزادسازی (ان‌مانت) درایو.
void mc_fs_unmount(FsVolume v);

// آزادسازی دستی درایو توسط کاربر (M22) و جلوگیری از مانت خودکار تا M21 یا جا زدن کارت جدید.
void mc_fs_user_release(FsVolume v);

// بازنشانی شمارنده و وضعیت تلاش مجدد مانت.
void mc_fs_mount_reset_retry();

// آیا درایو مانت شده است؟
bool mc_fs_is_mounted(FsVolume v);

// آیا رسانه (کارت SD یا فلش USB) جا زده شده است؟ (بند ۱۲.۸)
bool mc_fs_media_present(FsVolume v);

// آیا تلاش‌های مانت با شکست مواجه شده و رها شده است؟ (بند ۱۲.۸)
bool mc_fs_mount_failed(FsVolume v);

// باز کردن فهرست ریشه درایو برای پیمایش. true = موفق.
bool mc_fs_dir_open(FsVolume v);

// دریافت فایل یا پوشه بعدی. false = تمام شد یا خطا.
bool mc_fs_dir_next(char* name, uint16_t cap, uint32_t* size, bool* is_dir);

// بستن فهرست باز شده.
void mc_fs_dir_close();

// تست نوشتن و خواندن مجدد فایل آزمایشی MCTEST.TXT. true = موفق.
bool mc_fs_test_write(FsVolume v);

// مقدار فضای خالی درایو به مگابایت.
uint32_t mc_fs_free_mb(FsVolume v);

// مدیریت فایل برای چاپ از فایل (SD یا USB) (بند ۱۲.۳)
bool     mc_fs_file_open(FsVolume v, const char* name);
int32_t  mc_fs_file_read(uint8_t* buf, uint16_t cap);
bool     mc_fs_file_seek(uint32_t pos);
uint32_t mc_fs_file_size();
uint32_t mc_fs_file_pos();
bool     mc_fs_file_is_open();
void     mc_fs_file_close();

// وظیفه پایش و پردازش درخواست‌های دیباگ سیستم‌فایل (ثبت در زمان‌بند).
void mc_fs_poll();

}  // namespace mc
#endif
