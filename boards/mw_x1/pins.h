#pragma once
// فقط پوشه boards مجاز به include کردن هدرهای ST است
#include "stm32f4xx_hal.h"

/* =====================================================================
                 نقشه پین‌های برد Mks Robin Nano V3.1
                      نسخه کد : V1.0.0
                        میکروکنترلر : STM32F407VGT6
                      توسعه‌دهنده : Amir Gharzi
                      آخرین به‌روزرسانی : 1405/08/10
===================================================================== */

/*----- موتورهای محورها ---------------------------------------------------*/

//--------- محور_X ---------
// تراشه درایور       :A4988

#define MC_X_STEP_PORT                 GPIOE
#define MC_X_STEP_PIN                  GPIO_PIN_3
#define MC_X_DIR_PORT                  GPIOE
#define MC_X_DIR_PIN                   GPIO_PIN_2
#define MC_X_EN_PORT                   GPIOE
#define MC_X_EN_PIN                    GPIO_PIN_4

//--------- محور_Y ---------
// تراشه درایور       :A4988

#define MC_Y_STEP_PORT                 GPIOE
#define MC_Y_STEP_PIN                  GPIO_PIN_0
#define MC_Y_DIR_PORT                  GPIOB
#define MC_Y_DIR_PIN                   GPIO_PIN_9
#define MC_Y_EN_PORT                   GPIOE
#define MC_Y_EN_PIN                    GPIO_PIN_1

//--------- محور_Z ---------
// تراشه درایور       :A4988

#define MC_Z_STEP_PORT                 GPIOB
#define MC_Z_STEP_PIN                  GPIO_PIN_5
#define MC_Z_DIR_PORT                  GPIOB
#define MC_Z_DIR_PIN                   GPIO_PIN_4
#define MC_Z_EN_PORT                   GPIOB
#define MC_Z_EN_PIN                    GPIO_PIN_8

/*----- لیمیت سوئیچ محورها ---------------------------------------------------*/

//--------- محور_X ---------
// نوع لیمیت سوئیچ : NC
// سطح فعال        : HIGH (NC: عادی LOW، فعال یا قطع‌سیم HIGH؛ تست‌شده روی برد)
// پین: PD2 (قبلاً PA15 که پین JTDI دیباگر است و در دیباگ ناپایدار بود)

#define MC_X_LIMIT_MIN_PORT            GPIOD
#define MC_X_LIMIT_MIN_PIN             GPIO_PIN_2

//--------- محور_Y ---------
// نوع لیمیت سوئیچ : NC
// سطح فعال        : HIGH (NC: عادی LOW، فعال یا قطع‌سیم HIGH؛ تست‌شده روی برد)
// پین: PC8 (قبلاً PD2)

#define MC_Y_LIMIT_MIN_PORT            GPIOC
#define MC_Y_LIMIT_MIN_PIN             GPIO_PIN_8

//--------- محور_Z ---------
// نوع لیمیت سوئیچ : NC
// سطح فعال        : HIGH (NC: عادی LOW، فعال یا قطع‌سیم HIGH؛ تست‌شده روی برد)
// پین: PC4 (قبلاً PC8؛ همان پین سیگنال پراب BLTouch، پول‌آپ روی برد دارد)

#define MC_Z_LIMIT_MIN_PORT            GPIOC
#define MC_Z_LIMIT_MIN_PIN             GPIO_PIN_4

/*----- نمایشگر LCD -----------------------------------------------------------*/

// رابط      : SPI1
// تراشه لمس : ADS7843E
// تراشه LCD : ST7796S
// رزولوشن   : 480x320 (افقی، MADCTL 0x28، مد وارونگی فعال)
// LCD MKS TS35 V2

//--------- LCD ---------
#define MC_LCD_SCK_PORT                GPIOA         // SPI1_SCK
#define MC_LCD_SCK_PIN                 GPIO_PIN_5
#define MC_LCD_MISO_PORT               GPIOA         // SPI1_MISO
#define MC_LCD_MISO_PIN                GPIO_PIN_6
#define MC_LCD_MOSI_PORT               GPIOA         // SPI1_MOSI
#define MC_LCD_MOSI_PIN                GPIO_PIN_7
#define MC_LCD_CS_PORT                 GPIOD         // انتخاب تراشه نمایشگر
#define MC_LCD_CS_PIN                  GPIO_PIN_11
#define MC_LCD_RS_PORT                 GPIOD         // داده/دستور (RS)
#define MC_LCD_RS_PIN                  GPIO_PIN_10
#define MC_LCD_RES_PORT                GPIOC         // ریست
#define MC_LCD_RES_PIN                 GPIO_PIN_6
#define MC_LCD_BLK_PORT                GPIOD         // بک‌لایت (HIGH = روشن)
#define MC_LCD_BLK_PIN                 GPIO_PIN_13

//--------- لمس ---------
// تراشه لمس        : ADS7843E
// کالیبراسیون      : در دست اقدام
#define MC_TOUCH_CS_PORT               GPIOE         // انتخاب تراشه لمس
#define MC_TOUCH_CS_PIN                GPIO_PIN_14
#define MC_TOUCH_IRQ_PORT              GPIOE         // PEN, active-LOW, pull-up
#define MC_TOUCH_IRQ_PIN               GPIO_PIN_15

//--------- انکودر ---------
// گام بر کلیک       : در دست اقدام
// وارونه‌سازی جهت   : در دست اقدام
#define MC_ENC_A_PORT                  GPIOE
#define MC_ENC_A_PIN                   GPIO_PIN_8
#define MC_ENC_B_PORT                  GPIOE
#define MC_ENC_B_PIN                   GPIO_PIN_11
#define MC_ENC_BTN_PORT                GPIOE         // دکمه فشاری، active-LOW
#define MC_ENC_BTN_PIN                 GPIO_PIN_13

//--------- بازر ---------
// سطح فعال        : HIGH
// نوع             : فعال
#define MC_BUZZER_PORT                 GPIOC
#define MC_BUZZER_PIN                  GPIO_PIN_5

/*----- اکسترودر ------------------------------------------------------*/

//--------- موتور ---------
// تراشه درایور    :A4988
// Step Active     : لبه بالارونده (A4988)
// Dir Active      : در دست اقدام
// Enable Active   : LOW (فعال با LOW، پیش‌فرض غیرفعال توسط پول‌آپ روی برد)
// نام‌های EX_ قبلاً تغییر کرده‌اند
#define MC_EX_STEP_PORT                 GPIOD
#define MC_EX_STEP_PIN                  GPIO_PIN_6
#define MC_EX_DIR_PORT                  GPIOD
#define MC_EX_DIR_PIN                   GPIO_PIN_3
#define MC_EX_EN_PORT                   GPIOB
#define MC_EX_EN_PIN                    GPIO_PIN_3

//--------- فن فیلامنت ---------
// سطح فعال        : HIGH (ماسفت N، پایین‌کش روی گیت)
// تایمر PWM       : ندارد (PC14 تایمر سخت‌افزاری ندارد؛ PWM نرم‌افزاری)
#define MC_FAN_FILAMENT_PORT           GPIOC
#define MC_FAN_FILAMENT_PIN            GPIO_PIN_14

//--------- سنسور BLTouch ---------
// تایمر/کانال سروو: در دست اقدام
// سطح فعال پراب    : در دست اقدام
#define MC_BLTOUCH_SERVO_PORT          GPIOA         // کنترل سروو (PWM)
#define MC_BLTOUCH_SERVO_PIN           GPIO_PIN_8
// سیگنال پراب BLTouch در بند 6.5 روی ورودی Z-min (PC4) می‌آید؛ برای همین PinId جداگانه ندارد.

//--------- سنسور فیلامنت ---------
// سطح فعال        : HIGH
#define MC_FILAMENT_SENSOR_PORT        GPIOA
#define MC_FILAMENT_SENSOR_PIN         GPIO_PIN_4

//--------- هیتر ---------
// سطح فعال        : HIGH (ماسفت N، پایین‌کش روی گیت، هنگام ریست خاموش)
// حداکثر دما      : در دست اقدام
// PWM / Bang-Bang : در دست اقدام
#define MC_HEATER_EX_PORT              GPIOE
#define MC_HEATER_EX_PIN               GPIO_PIN_5

//--------- سنسور دما ---------
// نوع سنسور       : ترمیستور : در دست اقدام
// کانال ADC       : ADC1_IN11 (PC1) - در CubeMX تأیید شود
// مقدار پول‌آپ      : در دست اقدام
#define MC_SENSOR_TEMP_EX_PORT         GPIOC
#define MC_SENSOR_TEMP_EX_PIN          GPIO_PIN_1

/*----- بستر داغ -----------------------------------------------------------*/

//--------- هیتر ---------
// سطح فعال        : HIGH (ماسفت N، پایین‌کش روی گیت، هنگام ریست خاموش)
// حداکثر دما      : در دست اقدام
// PWM / Bang-Bang : در دست اقدام
#define MC_HEATER_BED_PORT             GPIOA
#define MC_HEATER_BED_PIN              GPIO_PIN_0

//--------- سنسور دما ---------
// نوع سنسور       : ترمیستور : در دست اقدام
// کانال ADC       : ADC1_IN10 (PC0) - در CubeMX تأیید شود
// مقدار پول‌آپ      : در دست اقدام
#define MC_SENSOR_TEMP_BED_PORT        GPIOC
#define MC_SENSOR_TEMP_BED_PIN         GPIO_PIN_0

/*----- وای‌فای ----------------------------------------------------------*/

// تراشه ماژول     : ESP8266 / ESP32 : در دست اقدام
// نرخ باود        : در دست اقدام

//--------- USART1 ---------
#define MC_RX_WIFI_PORT                GPIOA
#define MC_RX_WIFI_PIN                 GPIO_PIN_10
#define MC_TX_WIFI_PORT                GPIOA
#define MC_TX_WIFI_PIN                 GPIO_PIN_9
#define MC_IO0_WIFI_PORT               GPIOC
#define MC_IO0_WIFI_PIN                GPIO_PIN_13
#define MC_IO1_WIFI_PORT               GPIOC
#define MC_IO1_WIFI_PIN                GPIO_PIN_7
#define MC_CTRL_WIFI_PORT              GPIOE         // ریست وای‌فای
#define MC_CTRL_WIFI_PIN               GPIO_PIN_9    // ریست وای‌فای

//--------- SPI2 ---------
// نکته: پین‌های SCK / MISO / MOSI با تراشه فلش (SPI2) مشترک هستند
#define MC_CS_WIFI_PORT                GPIOC
#define MC_CS_WIFI_PIN                 GPIO_PIN_15
#define MC_SCK_WIFI_PORT               GPIOB
#define MC_SCK_WIFI_PIN                GPIO_PIN_13
#define MC_MISO_WIFI_PORT              GPIOC
#define MC_MISO_WIFI_PIN               GPIO_PIN_2
#define MC_MOSI_WIFI_PORT              GPIOC
#define MC_MOSI_WIFI_PIN               GPIO_PIN_3

/*----- USB_Usart -----------------------------------------------------*/

// حالت            : Device / CDC : Device (CDC)
// سرعت           : در دست اقدام
#define MC_USB_USART_DN_PORT           GPIOA         // پین USB D-
#define MC_USB_USART_DN_PIN            GPIO_PIN_11
#define MC_USB_USART_DP_PORT           GPIOA         // پین USB D+
#define MC_USB_USART_DP_PIN            GPIO_PIN_12
// غیرفعال: PA14 همان SWCLK (ST-Link) است. تا تأیید کاربرد از روی نقشه برد استفاده نشه.
// #define MC_USB_USART_CTRL_PORT         GPIOA
// #define MC_USB_USART_CTRL_PIN          GPIO_PIN_14

/*----- USB_OTG -------------------------------------------------------*/

// حالت            : Host / Device : Host (فلش USB)
// سرعت           : در دست اقدام
#define MC_USB_OTG_DM_PORT             GPIOB         // پین USB D-
#define MC_USB_OTG_DM_PIN              GPIO_PIN_14
#define MC_USB_OTG_DP_PORT             GPIOB         // پین USB D+
#define MC_USB_OTG_DP_PIN              GPIO_PIN_15

/*----- کارت SD -------------------------------------------------------*/

// رابط            : SPI / SDIO : SPI (SPI3)
// سیستم فایل      : FatFs : در دست اقدام
// سطح فعال تشخیص : در دست اقدام (روی برد پول‌آپ ۱۰K؛ احتمالاً با کارت LOW می‌شود، باید تست شود)
#define MC_SD_CS_PORT                  GPIOC
#define MC_SD_CS_PIN                   GPIO_PIN_9
#define MC_SD_MOSI_PORT                GPIOC
#define MC_SD_MOSI_PIN                 GPIO_PIN_12
#define MC_SD_SCK_PORT                 GPIOC
#define MC_SD_SCK_PIN                  GPIO_PIN_10
#define MC_SD_MISO_PORT                GPIOC
#define MC_SD_MISO_PIN                 GPIO_PIN_11
#define MC_SD_DET_PORT                 GPIOD         // تشخیص کارت
#define MC_SD_DET_PIN                  GPIO_PIN_12

/*----- تراشه‌های حافظه -----------------------------------------------------*/

//--------- فلش (W25Q64JVSSIQ) ---------
// رابط            : SPI2
// ظرفیت           : 64 مگابیت
// کاربرد          : در دست اقدام
#define MC_FL_CS_PORT                  GPIOB
#define MC_FL_CS_PIN                   GPIO_PIN_12
#define MC_FL_MOSI_PORT                GPIOC
#define MC_FL_MOSI_PIN                 GPIO_PIN_3
#define MC_FL_SCK_PORT                 GPIOB
#define MC_FL_SCK_PIN                  GPIO_PIN_13
#define MC_FL_MISO_PORT                GPIOC
#define MC_FL_MISO_PIN                 GPIO_PIN_2

//--------- ای‌پاروم (AT24C32D) ---------
// رابط            : I2C
// آدرس I2C        : 0x50 (7 بیتی؛ A0 تا A2 به GND)
// ظرفیت           : 32 کیلوبیت
#define MC_EEPROM_SCL_PORT             GPIOB
#define MC_EEPROM_SCL_PIN              GPIO_PIN_6
#define MC_EEPROM_SDA_PORT             GPIOB
#define MC_EEPROM_SDA_PIN              GPIO_PIN_7

/*----- کلیدها ----------------------------------------------------------*/

// سطح فعال        : LOW (فشرده = LOW؛ تست‌شده روی برد)
// تنظیمات پول-آپ   : START: پول‌آپ بیرونی روی برد. STOP: پایین‌کش بیرونی 100K (R5)، پس pull-up داخلی MCU باید فعال شود.
#define MC_KEY_START_PORT              GPIOE         // کلید شروع
#define MC_KEY_START_PIN               GPIO_PIN_6
#define MC_KEY_STOP_PORT               GPIOB         // کلید توقف
#define MC_KEY_STOP_PIN                GPIO_PIN_2

/*----- STLINK v2 (SWD) -----------------------------------------------*/

#define MC_SWDIO_PORT                  GPIOA
#define MC_SWDIO_PIN                   GPIO_PIN_13
#define MC_SWCLK_PORT                  GPIOA
#define MC_SWCLK_PIN                   GPIO_PIN_14
