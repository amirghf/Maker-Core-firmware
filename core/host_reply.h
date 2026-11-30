#pragma once
// پاسخ‌ها به کامپیوتر (میزبان) مثل Marlin: ok ، خطا ، busy ، echo.
// فقط از hal_serial استفاده می‌کند. هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>

namespace mc {

// تنظیم حالت پاسخ برای دستورهای فایل (true = حالت فایل، ok فرستاده نمی‌شود) (بند ۱۲.۳)
void mc_reply_set_file_mode(bool on);

// «ok» می‌فرستد.
void mc_reply_ok();
// «ok <متن>» و خط جدید می‌فرستد (مثل جواب M105 در Marlin). ok جدا بعدش فرستاده نمی‌شود.
void mc_reply_ok_line(const char* text);
// «Error:<text>» و بعدش «ok» می‌فرستد.
void mc_reply_error(const char* text);
// «Error:Command failed: <حرف><شماره>» و بعدش «ok» (وقتی تابع یک دستور Error برگرداند).
void mc_reply_command_failed(char letter, uint16_t number);
// «echo:Unknown command: "<line>"» و بعدش «ok».
void mc_reply_unknown(const char* line);
// «echo:busy: processing» می‌فرستد (بدون ok).
void mc_reply_busy();
// یک خط متن (با خط جدید) برای کامپیوتر می‌فرستد، بدون ok. (ok را توزیع‌کننده بعد از تمام شدن دستور می‌فرستد.)
void mc_reply_line(const char* text);

}  // namespace mc
