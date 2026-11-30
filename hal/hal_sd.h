#pragma once
// رابط درایور کارت SD روی SPI3 مستقل از برد. هیچ هدر ST اینجا include نمی‌شود.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

// خواندن پین PD12 با دیبانس. true = کارت جا زده شده است.
bool mc_sd_hw_card_present();

// راه‌اندازی اولیه درایور سخت‌افزاری SD.
void mc_sd_hw_init();

// راه‌اندازی مجدد درایور سخت‌افزاری SD (اگر کارت حاضر است).
void mc_sd_hw_reinit();

// وظیفه پایش و راه‌اندازی قدم‌به‌قدم بدون انتظار طولانی (ثبت در زمان‌بند).
void mc_sd_hw_poll();

// آیا کارت SD به طور کامل راه‌اندازی شده و آماده خواندن/نوشتن است؟
bool mc_sd_hw_ready();

// نوع کارت شناسایی‌شده: 0 = هیچ، 1 = SDSC (آدرس بایت)، 2 = SDHC/SDXC (آدرس سکتور).
uint8_t mc_sd_hw_type();

// تعداد کل سکتورهای ۵۱۲ بایتی کارت. اگر کارت آماده نباشد ۰ برمی‌گرداند.
uint32_t mc_sd_hw_sector_count();

// خواندن count سکتور ۵۱۲ بایتی از شماره sector به بافر buf. true = موفق.
bool mc_sd_hw_read(uint32_t sector, uint8_t* buf, uint32_t count);

// نوشتن count سکتور ۵۱۲ بایتی از بافر buf به شماره sector. true = موفق.
bool mc_sd_hw_write(uint32_t sector, const uint8_t* buf, uint32_t count);

}  // namespace mc
#endif
