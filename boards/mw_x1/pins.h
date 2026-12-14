#pragma once
// Only boards folder is allowed to include ST headers
#include "stm32f4xx_hal.h"

/* =====================================================================
                 Mks Robin Nano V3.1 Board Pinout
                      Code Version : V1.0.0
                      Microcontroller : STM32F407VGT6
                      Developer : Amir Gharzi
                      Last Update : 1405/08/10
===================================================================== */

/*----- Axis Stepper Motors ---------------------------------------------------*/

//--------- X-Axis ---------
// Driver chip       :A4988

#define MC_X_STEP_PORT                 GPIOE
#define MC_X_STEP_PIN                  GPIO_PIN_3
#define MC_X_DIR_PORT                  GPIOE
#define MC_X_DIR_PIN                   GPIO_PIN_2
#define MC_X_EN_PORT                   GPIOE
#define MC_X_EN_PIN                    GPIO_PIN_4

//--------- Y-Axis ---------
// Driver chip       :A4988

#define MC_Y_STEP_PORT                 GPIOE
#define MC_Y_STEP_PIN                  GPIO_PIN_0
#define MC_Y_DIR_PORT                  GPIOB
#define MC_Y_DIR_PIN                   GPIO_PIN_9
#define MC_Y_EN_PORT                   GPIOE
#define MC_Y_EN_PIN                    GPIO_PIN_1

//--------- Z-Axis ---------
// Driver chip       :A4988

#define MC_Z_STEP_PORT                 GPIOB
#define MC_Z_STEP_PIN                  GPIO_PIN_5
#define MC_Z_DIR_PORT                  GPIOB
#define MC_Z_DIR_PIN                   GPIO_PIN_4
#define MC_Z_EN_PORT                   GPIOB
#define MC_Z_EN_PIN                    GPIO_PIN_8

/*----- Axis Endstops / Limit Switches ---------------------------------------*/

//--------- X-Axis ---------
// Endstop type    : NC
// Active level    : HIGH (NC: normal LOW, triggered/unplugged HIGH; tested on board)
// Pin: PD2 (previously PA15 which is debugger JTDI pin and was unstable during debug)

#define MC_X_LIMIT_MIN_PORT            GPIOD
#define MC_X_LIMIT_MIN_PIN             GPIO_PIN_2

//--------- Y-Axis ---------
// Endstop type    : NC
// Active level    : HIGH (NC: normal LOW, triggered/unplugged HIGH; tested on board)
// Pin: PC8 (previously PD2)

#define MC_Y_LIMIT_MIN_PORT            GPIOC
#define MC_Y_LIMIT_MIN_PIN             GPIO_PIN_8

//--------- Z-Axis ---------
// Endstop type    : NC
// Active level    : HIGH (NC: normal LOW, triggered/unplugged HIGH; tested on board)
// Pin: PC4 (previously PC8; same as BLTouch probe signal, has pull-up on board)

#define MC_Z_LIMIT_MIN_PORT            GPIOC
#define MC_Z_LIMIT_MIN_PIN             GPIO_PIN_4

/*----- LCD Display -----------------------------------------------------------*/

// Interface   : SPI1
// Touch chip  : ADS7843E
// LCD chip    : ST7796S
// Resolution  : 480x320 (landscape, MADCTL 0x28, inversion mode enabled)
// LCD MKS TS35 V2

//--------- LCD ---------
#define MC_LCD_SCK_PORT                GPIOA         // SPI1_SCK
#define MC_LCD_SCK_PIN                 GPIO_PIN_5
#define MC_LCD_MISO_PORT               GPIOA         // SPI1_MISO
#define MC_LCD_MISO_PIN                GPIO_PIN_6
#define MC_LCD_MOSI_PORT               GPIOA         // SPI1_MOSI
#define MC_LCD_MOSI_PIN                GPIO_PIN_7
#define MC_LCD_CS_PORT                 GPIOD         // Display chip select
#define MC_LCD_CS_PIN                  GPIO_PIN_11
#define MC_LCD_RS_PORT                 GPIOD         // Data/Command (RS)
#define MC_LCD_RS_PIN                  GPIO_PIN_10
#define MC_LCD_RES_PORT                GPIOC         // Reset
#define MC_LCD_RES_PIN                 GPIO_PIN_6
#define MC_LCD_BLK_PORT                GPIOD         // Backlight (HIGH = ON)
#define MC_LCD_BLK_PIN                 GPIO_PIN_13

//--------- Touch ---------
// Touch chip       : ADS7843E
// Calibration      : Work in progress
#define MC_TOUCH_CS_PORT               GPIOE         // Touch chip select
#define MC_TOUCH_CS_PIN                GPIO_PIN_14
#define MC_TOUCH_IRQ_PORT              GPIOE         // PEN, active-LOW, pull-up
#define MC_TOUCH_IRQ_PIN               GPIO_PIN_15

//--------- Encoder ---------
// Steps per click   : Work in progress
// Direction invert  : Work in progress
#define MC_ENC_A_PORT                  GPIOE
#define MC_ENC_A_PIN                   GPIO_PIN_8
#define MC_ENC_B_PORT                  GPIOE
#define MC_ENC_B_PIN                   GPIO_PIN_11
#define MC_ENC_BTN_PORT                GPIOE         // Push button, active-LOW
#define MC_ENC_BTN_PIN                 GPIO_PIN_13

//--------- Buzzer ---------
// Active level    : HIGH
// Type            : Active buzzer
#define MC_BUZZER_PORT                 GPIOC
#define MC_BUZZER_PIN                  GPIO_PIN_5

/*----- Extruder ------------------------------------------------------*/

//--------- Motor ---------
// Driver chip    :A4988
// Step Active    : Rising edge (A4988)
// Dir Active     : Work in progress
// Enable Active  : LOW (active LOW, default disabled by pull-up on board)
// EX_ names previously updated
#define MC_EX_STEP_PORT                 GPIOD
#define MC_EX_STEP_PIN                  GPIO_PIN_6
#define MC_EX_DIR_PORT                  GPIOD
#define MC_EX_DIR_PIN                   GPIO_PIN_3
#define MC_EX_EN_PORT                   GPIOB
#define MC_EX_EN_PIN                    GPIO_PIN_3

//--------- Filament Fan ---------
// Active level    : HIGH (N-MOSFET, pull-down on gate)
// PWM Timer       : None (PC14 has no hardware timer; software PWM)
#define MC_FAN_FILAMENT_PORT           GPIOC
#define MC_FAN_FILAMENT_PIN            GPIO_PIN_14

//--------- BLTouch Sensor ---------
// Servo Timer/Channel: Work in progress
// Probe Active level  : Work in progress
#define MC_BLTOUCH_SERVO_PORT          GPIOA         // Servo control (PWM)
#define MC_BLTOUCH_SERVO_PIN           GPIO_PIN_8
// BLTouch probe signal connects to Z-min (PC4) input in step 6.5; therefore has no separate PinId.

//--------- Filament Sensor ---------
// Active level    : HIGH
#define MC_FILAMENT_SENSOR_PORT        GPIOA
#define MC_FILAMENT_SENSOR_PIN         GPIO_PIN_4

//--------- Heater ---------
// Active level    : HIGH (N-MOSFET, pull-down on gate, OFF at reset)
// Max temperature : Work in progress
// PWM / Bang-Bang : Work in progress
#define MC_HEATER_EX_PORT              GPIOE
#define MC_HEATER_EX_PIN               GPIO_PIN_5

//--------- Temperature Sensor ---------
// Sensor type     : Thermistor : Work in progress
// ADC Channel     : ADC1_IN11 (PC1) - verify in CubeMX
// Pull-up value   : Work in progress
#define MC_SENSOR_TEMP_EX_PORT         GPIOC
#define MC_SENSOR_TEMP_EX_PIN          GPIO_PIN_1

/*----- Heated Bed -----------------------------------------------------------*/

//--------- Heater ---------
// Active level    : HIGH (N-MOSFET, pull-down on gate, OFF at reset)
// Max temperature : Work in progress
// PWM / Bang-Bang : Work in progress
#define MC_HEATER_BED_PORT             GPIOA
#define MC_HEATER_BED_PIN              GPIO_PIN_0

//--------- Temperature Sensor ---------
// Sensor type     : Thermistor : Work in progress
// ADC Channel     : ADC1_IN10 (PC0) - verify in CubeMX
// Pull-up value   : Work in progress
#define MC_SENSOR_TEMP_BED_PORT        GPIOC
#define MC_SENSOR_TEMP_BED_PIN         GPIO_PIN_0

/*----- Wi-Fi ----------------------------------------------------------*/

// Module chip     : ESP8266 / ESP32 : Work in progress
// Baud rate       : Work in progress

//--------- USART1 ---------
#define MC_RX_WIFI_PORT                GPIOA
#define MC_RX_WIFI_PIN                 GPIO_PIN_10
#define MC_TX_WIFI_PORT                GPIOA
#define MC_TX_WIFI_PIN                 GPIO_PIN_9
#define MC_IO0_WIFI_PORT               GPIOC
#define MC_IO0_WIFI_PIN                GPIO_PIN_13
#define MC_IO1_WIFI_PORT               GPIOC
#define MC_IO1_WIFI_PIN                GPIO_PIN_7
#define MC_CTRL_WIFI_PORT              GPIOE         // Wi-Fi Reset
#define MC_CTRL_WIFI_PIN               GPIO_PIN_9    // Wi-Fi Reset

//--------- SPI2 ---------
// Note: SCK / MISO / MOSI pins are shared with Flash chip (SPI2)
#define MC_CS_WIFI_PORT                GPIOC
#define MC_CS_WIFI_PIN                 GPIO_PIN_15
#define MC_SCK_WIFI_PORT               GPIOB
#define MC_SCK_WIFI_PIN                GPIO_PIN_13
#define MC_MISO_WIFI_PORT              GPIOC
#define MC_MISO_WIFI_PIN               GPIO_PIN_2
#define MC_MOSI_WIFI_PORT              GPIOC
#define MC_MOSI_WIFI_PIN               GPIO_PIN_3

/*----- USB_Usart -----------------------------------------------------*/

// Mode            : Device / CDC : Device (CDC)
// Speed           : Work in progress
#define MC_USB_USART_DN_PORT           GPIOA         // USB D- pin
#define MC_USB_USART_DN_PIN            GPIO_PIN_11
#define MC_USB_USART_DP_PORT           GPIOA         // USB D+ pin
#define MC_USB_USART_DP_PIN            GPIO_PIN_12
// Disabled: PA14 is SWCLK (ST-Link). Do not use until pinout usage is confirmed.
// #define MC_USB_USART_CTRL_PORT         GPIOA
// #define MC_USB_USART_CTRL_PIN          GPIO_PIN_14

/*----- USB_OTG -------------------------------------------------------*/

// Mode            : Host / Device : Host (USB Flash)
// Speed           : Work in progress
#define MC_USB_OTG_DM_PORT             GPIOB         // USB D- pin
#define MC_USB_OTG_DM_PIN              GPIO_PIN_14
#define MC_USB_OTG_DP_PORT             GPIOB         // USB D+ pin
#define MC_USB_OTG_DP_PIN              GPIO_PIN_15

/*----- SD Card -------------------------------------------------------*/

// Interface       : SPI / SDIO : SPI (SPI3)
// File system     : FatFs : Work in progress
// Detect active level : Work in progress (10K pull-up on board; likely goes LOW with card inserted, needs testing)
#define MC_SD_CS_PORT                  GPIOC
#define MC_SD_CS_PIN                   GPIO_PIN_9
#define MC_SD_MOSI_PORT                GPIOC
#define MC_SD_MOSI_PIN                 GPIO_PIN_12
#define MC_SD_SCK_PORT                 GPIOC
#define MC_SD_SCK_PIN                  GPIO_PIN_10
#define MC_SD_MISO_PORT                GPIOC
#define MC_SD_MISO_PIN                 GPIO_PIN_11
#define MC_SD_DET_PORT                 GPIOD         // Card Detect
#define MC_SD_DET_PIN                  GPIO_PIN_12

/*----- Memory Chips -----------------------------------------------------*/

//--------- Flash (W25Q64JVSSIQ) ---------
// Interface       : SPI2
// Capacity        : 64 Mbit
// Usage           : Work in progress
#define MC_FL_CS_PORT                  GPIOB
#define MC_FL_CS_PIN                   GPIO_PIN_12
#define MC_FL_MOSI_PORT                GPIOC
#define MC_FL_MOSI_PIN                 GPIO_PIN_3
#define MC_FL_SCK_PORT                 GPIOB
#define MC_FL_SCK_PIN                  GPIO_PIN_13
#define MC_FL_MISO_PORT                GPIOC
#define MC_FL_MISO_PIN                 GPIO_PIN_2

//--------- EEPROM (AT24C32D) ---------
// Interface       : I2C
// I2C Address     : 0x50 (7-bit; A0 to A2 tied to GND)
// Capacity        : 32 Kbit
#define MC_EEPROM_SCL_PORT             GPIOB
#define MC_EEPROM_SCL_PIN              GPIO_PIN_6
#define MC_EEPROM_SDA_PORT             GPIOB
#define MC_EEPROM_SDA_PIN              GPIO_PIN_7

/*----- Keys / Buttons --------------------------------------------------*/

// Active level    : LOW (Pressed = LOW; tested on board)
// Pull-up settings : START: External pull-up on board. STOP: External 100K pull-down (R5), so MCU internal pull-up must be enabled.
#define MC_KEY_START_PORT              GPIOE         // Start button
#define MC_KEY_START_PIN               GPIO_PIN_6
#define MC_KEY_STOP_PORT               GPIOB         // Stop button
#define MC_KEY_STOP_PIN                GPIO_PIN_2

/*----- STLINK v2 (SWD) -----------------------------------------------*/

#define MC_SWDIO_PORT                  GPIOA
#define MC_SWDIO_PIN                   GPIO_PIN_13
#define MC_SWCLK_PORT                  GPIOA
#define MC_SWCLK_PIN                   GPIO_PIN_14
