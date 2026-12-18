#pragma once
/* =====================================================================
   Example only. Not part of the build.
   Pin Map Example Header for MakerCore Board Configuration (step 15.7).

   This file provides an educational and reference implementation of a
   board pin mapping header for MakerCore firmware on STM32 microcontrollers.
   Each pin definition consists of two macros:
     - MC_<NAME>_PORT: GPIO port pointer (e.g. GPIOA, GPIOB, etc.)
     - MC_<NAME>_PIN:  GPIO pin mask (e.g. GPIO_PIN_0, GPIO_PIN_1, etc.)

   Active Level & Pull Configuration Conventions:
     - Motor STEP: Rising edge trigger on STEP pin.
     - Motor DIR:  Direction control (HIGH = CW/CCW depending on axis invert config).
     - Motor EN:   Active-LOW for typical A4988/TMC drivers (0 = Enabled, 1 = Disabled).
     - Endstops:   NC (Normally Closed) switches return LOW when closed, HIGH when hit/open.
                   Internal or external pull-up resistor required.
     - Heaters/Fans: Active-HIGH (1 = Heater/Fan ON, 0 = OFF) via N-MOSFET.
     - Thermistors: Connected to ADC pins with external voltage divider (4.7K pull-up to 3.3V).
     - Buttons/Keys: Active-LOW (Pressed = 0, Released = 1) with pull-up resistor.
     - SPI/I2C/UART: Standard STM32 peripheral pin mapping.
===================================================================== */

/*----- Axis Stepper Motors ---------------------------------------------------
   Each axis requires STEP, DIR, and EN (Enable) pin definitions.
   STEP: Pulse output to advance motor by one step.
   DIR:  Output signal setting rotation direction.
   EN:   Output signal enabling driver stage (LOW = Active/Enabled).
-----------------------------------------------------------------------------*/

//--------- X-Axis ---------
#define MC_X_STEP_PORT                 GPIOE
#define MC_X_STEP_PIN                  GPIO_PIN_3
#define MC_X_DIR_PORT                  GPIOE
#define MC_X_DIR_PIN                   GPIO_PIN_2
#define MC_X_EN_PORT                   GPIOE
#define MC_X_EN_PIN                    GPIO_PIN_4

//--------- Y-Axis ---------
#define MC_Y_STEP_PORT                 GPIOE
#define MC_Y_STEP_PIN                  GPIO_PIN_0
#define MC_Y_DIR_PORT                  GPIOB
#define MC_Y_DIR_PIN                   GPIO_PIN_9
#define MC_Y_EN_PORT                   GPIOE
#define MC_Y_EN_PIN                    GPIO_PIN_1

//--------- Z-Axis ---------
#define MC_Z_STEP_PORT                 GPIOB
#define MC_Z_STEP_PIN                  GPIO_PIN_5
#define MC_Z_DIR_PORT                  GPIOB
#define MC_Z_DIR_PIN                   GPIO_PIN_4
#define MC_Z_EN_PORT                   GPIOB
#define MC_Z_EN_PIN                    GPIO_PIN_8

/*----- Axis Endstops / Limit Switches ---------------------------------------
   Endstops detect physical travel limits for homing.
   Type: NC (Normally Closed) or NO (Normally Open).
   Active Level: HIGH when triggered/open. MCU pull-up enabled.
-----------------------------------------------------------------------------*/

//--------- X-Axis Limit ---------
#define MC_X_LIMIT_MIN_PORT            GPIOD
#define MC_X_LIMIT_MIN_PIN             GPIO_PIN_2

//--------- Y-Axis Limit ---------
#define MC_Y_LIMIT_MIN_PORT            GPIOC
#define MC_Y_LIMIT_MIN_PIN             GPIO_PIN_8

//--------- Z-Axis Limit ---------
#define MC_Z_LIMIT_MIN_PORT            GPIOC
#define MC_Z_LIMIT_MIN_PIN             GPIO_PIN_4

/*----- LCD Display -----------------------------------------------------------
   SPI Interface and control pins for ST7796S or similar TFT LCD controller.
   SCK/MISO/MOSI: SPI bus signals.
   CS: Chip Select (Active-LOW).
   RS: Register Select / Data/Command switch (LOW = Command, HIGH = Data).
   RES: Reset pin (Active-LOW).
   BLK: Backlight Control (Active-HIGH).
-----------------------------------------------------------------------------*/

#define MC_LCD_SCK_PORT                GPIOA
#define MC_LCD_SCK_PIN                 GPIO_PIN_5
#define MC_LCD_MISO_PORT               GPIOA
#define MC_LCD_MISO_PIN                GPIO_PIN_6
#define MC_LCD_MOSI_PORT               GPIOA
#define MC_LCD_MOSI_PIN                GPIO_PIN_7
#define MC_LCD_CS_PORT                 GPIOD
#define MC_LCD_CS_PIN                  GPIO_PIN_11
#define MC_LCD_RS_PORT                 GPIOD
#define MC_LCD_RS_PIN                  GPIO_PIN_10
#define MC_LCD_RES_PORT                GPIOC
#define MC_LCD_RES_PIN                 GPIO_PIN_6
#define MC_LCD_BLK_PORT                GPIOD
#define MC_LCD_BLK_PIN                 GPIO_PIN_13

/*----- Touch Screen Controller -----------------------------------------------
   Resistive touch controller (e.g. ADS7843E / XPT2046) signals.
   CS: Chip Select (Active-LOW).
   IRQ: Interrupt output (Active-LOW when screen touched).
-----------------------------------------------------------------------------*/

#define MC_TOUCH_CS_PORT               GPIOE
#define MC_TOUCH_CS_PIN                GPIO_PIN_14
#define MC_TOUCH_IRQ_PORT              GPIOE
#define MC_TOUCH_IRQ_PIN               GPIO_PIN_15

/*----- Rotary Encoder & Navigation -------------------------------------------
   Quadrature rotary encoder for menu navigation.
   A/B: Quadrature phase inputs (MCU pull-up enabled).
   BTN: Push button switch (Active-LOW, MCU pull-up enabled).
-----------------------------------------------------------------------------*/

#define MC_ENC_A_PORT                  GPIOE
#define MC_ENC_A_PIN                   GPIO_PIN_8
#define MC_ENC_B_PORT                  GPIOE
#define MC_ENC_B_PIN                   GPIO_PIN_11
#define MC_ENC_BTN_PORT                GPIOE
#define MC_ENC_BTN_PIN                 GPIO_PIN_13

/*----- Buzzer / Audio Feedback -----------------------------------------------
   Active piezo buzzer for key click, warnings, and alerts.
   Active Level: Active-HIGH (1 = Sound ON, 0 = OFF).
-----------------------------------------------------------------------------*/

#define MC_BUZZER_PORT                 GPIOC
#define MC_BUZZER_PIN                  GPIO_PIN_5

/*----- Extruder & Toolhead ---------------------------------------------------
   Extruder stepper, cooling fan, probe servo, filament runout sensor, heater,
   and thermistor temperature sensor.
-----------------------------------------------------------------------------*/

//--------- Extruder Motor ---------
#define MC_EX_STEP_PORT                 GPIOD
#define MC_EX_STEP_PIN                  GPIO_PIN_6
#define MC_EX_DIR_PORT                  GPIOD
#define MC_EX_DIR_PIN                   GPIO_PIN_3
#define MC_EX_EN_PORT                   GPIOB
#define MC_EX_EN_PIN                    GPIO_PIN_3

//--------- Filament Cooling Fan ---------
// Active Level: Active-HIGH (N-MOSFET gate drive).
#define MC_FAN_FILAMENT_PORT           GPIOC
#define MC_FAN_FILAMENT_PIN            GPIO_PIN_14

//--------- BLTouch Probe Servo Control ---------
// Servo PWM control output signal for BLTouch deploy/stow commands.
#define MC_BLTOUCH_SERVO_PORT          GPIOA
#define MC_BLTOUCH_SERVO_PIN           GPIO_PIN_8

//--------- Filament Runout Sensor ---------
// Active Level: HIGH = Filament runout detected (No filament), LOW = Filament present.
#define MC_FILAMENT_SENSOR_PORT        GPIOA
#define MC_FILAMENT_SENSOR_PIN         GPIO_PIN_4

//--------- Extruder Hotend Heater ---------
// Active Level: Active-HIGH (N-MOSFET heater switch).
#define MC_HEATER_EX_PORT              GPIOE
#define MC_HEATER_EX_PIN               GPIO_PIN_5

//--------- Extruder Thermistor Sensor ---------
// ADC analog input pin for NTC thermistor sensor divider circuit.
#define MC_SENSOR_TEMP_EX_PORT         GPIOC
#define MC_SENSOR_TEMP_EX_PIN          GPIO_PIN_1

/*----- Heated Bed ------------------------------------------------------------
   Bed heater MOSFET control and thermistor temperature sensor input.
-----------------------------------------------------------------------------*/

//--------- Bed Heater ---------
// Active Level: Active-HIGH (N-MOSFET heater switch).
#define MC_HEATER_BED_PORT             GPIOA
#define MC_HEATER_BED_PIN              GPIO_PIN_0

//--------- Bed Thermistor Sensor ---------
// ADC analog input pin for NTC bed thermistor sensor divider circuit.
#define MC_SENSOR_TEMP_BED_PORT        GPIOC
#define MC_SENSOR_TEMP_BED_PIN         GPIO_PIN_0

/*----- Wi-Fi Communication Interface -----------------------------------------
   ESP8266 / ESP32 Wi-Fi module control lines via USART1 and SPI2 interface.
   TX/RX: Serial data lines.
   IO0/IO1: Boot mode / GPIO control signals.
   CTRL: Module Reset pin (Active-LOW).
   CS/SCK/MISO/MOSI: SPI bus interface for high-speed Wi-Fi data transfers.
-----------------------------------------------------------------------------*/

//--------- USART1 Interface ---------
#define MC_RX_WIFI_PORT                GPIOA
#define MC_RX_WIFI_PIN                 GPIO_PIN_10
#define MC_TX_WIFI_PORT                GPIOA
#define MC_TX_WIFI_PIN                 GPIO_PIN_9
#define MC_IO0_WIFI_PORT               GPIOC
#define MC_IO0_WIFI_PIN                GPIO_PIN_13
#define MC_IO1_WIFI_PORT               GPIOC
#define MC_IO1_WIFI_PIN                GPIO_PIN_7
#define MC_CTRL_WIFI_PORT              GPIOE
#define MC_CTRL_WIFI_PIN               GPIO_PIN_9

//--------- SPI2 Interface ---------
#define MC_CS_WIFI_PORT                GPIOC
#define MC_CS_WIFI_PIN                 GPIO_PIN_15
#define MC_SCK_WIFI_PORT               GPIOB
#define MC_SCK_WIFI_PIN                GPIO_PIN_13
#define MC_MISO_WIFI_PORT              GPIOC
#define MC_MISO_WIFI_PIN               GPIO_PIN_2
#define MC_MOSI_WIFI_PORT              GPIOC
#define MC_MOSI_WIFI_PIN               GPIO_PIN_3

/*----- USB Serial / CDC Communications ---------------------------------------
   USB Full Speed D- and D+ lines for virtual COM port host communication.
   DN: USB Data Minus (PA11).
   DP: USB Data Plus (PA12).
   CTRL: USB Pull-up / Enumerate Control pin (PA14 / optional).
-----------------------------------------------------------------------------*/

#define MC_USB_USART_DN_PORT           GPIOA
#define MC_USB_USART_DN_PIN            GPIO_PIN_11
#define MC_USB_USART_DP_PORT           GPIOA
#define MC_USB_USART_DP_PIN            GPIO_PIN_12
#define MC_USB_USART_CTRL_PORT         GPIOA
#define MC_USB_USART_CTRL_PIN          GPIO_PIN_14

/*----- USB OTG Host Interface ------------------------------------------------
   USB Host interface for USB flash memory drives.
   DM: USB Data Minus (PB14).
   DP: USB Data Plus (PB15).
-----------------------------------------------------------------------------*/

#define MC_USB_OTG_DM_PORT             GPIOB
#define MC_USB_OTG_DM_PIN              GPIO_PIN_14
#define MC_USB_OTG_DP_PORT             GPIOB
#define MC_USB_OTG_DP_PIN              GPIO_PIN_15

/*----- SD Card Interface (SPI3) ---------------------------------------------
   SPI interface pins for SD card reader slot.
   CS: Chip Select (Active-LOW).
   MOSI/SCK/MISO: SPI3 bus communication lines.
   DET: Card Detect switch pin (Active-LOW when card inserted).
-----------------------------------------------------------------------------*/

#define MC_SD_CS_PORT                  GPIOC
#define MC_SD_CS_PIN                   GPIO_PIN_9
#define MC_SD_MOSI_PORT                GPIOC
#define MC_SD_MOSI_PIN                 GPIO_PIN_12
#define MC_SD_SCK_PORT                 GPIOC
#define MC_SD_SCK_PIN                  GPIO_PIN_10
#define MC_SD_MISO_PORT                GPIOC
#define MC_SD_MISO_PIN                 GPIO_PIN_11
#define MC_SD_DET_PORT                 GPIOD
#define MC_SD_DET_PIN                  GPIO_PIN_12

/*----- Onboard Memory Chips --------------------------------------------------
   Flash memory (W25Q64) and EEPROM memory (AT24C32) chip hardware pinout.
-----------------------------------------------------------------------------*/

//--------- SPI Flash (W25Q64JVSSIQ) ---------
#define MC_FL_CS_PORT                  GPIOB
#define MC_FL_CS_PIN                   GPIO_PIN_12
#define MC_FL_MOSI_PORT                GPIOC
#define MC_FL_MOSI_PIN                 GPIO_PIN_3
#define MC_FL_SCK_PORT                 GPIOB
#define MC_FL_SCK_PIN                  GPIO_PIN_13
#define MC_FL_MISO_PORT                GPIOC
#define MC_FL_MISO_PIN                 GPIO_PIN_2

//--------- I2C EEPROM (AT24C32D) ---------
#define MC_EEPROM_SCL_PORT             GPIOB
#define MC_EEPROM_SCL_PIN              GPIO_PIN_6
#define MC_EEPROM_SDA_PORT             GPIOB
#define MC_EEPROM_SDA_PIN              GPIO_PIN_7

/*----- Physical Front Panel Keys / Buttons -----------------------------------
   Hardware push buttons for START and STOP/PAUSE printer operations.
   Active Level: Active-LOW (Pressed = 0). MCU internal pull-up required.
-----------------------------------------------------------------------------*/

#define MC_KEY_START_PORT              GPIOE
#define MC_KEY_START_PIN               GPIO_PIN_6
#define MC_KEY_STOP_PORT               GPIOB
#define MC_KEY_STOP_PIN                GPIO_PIN_2

/*----- ST-Link Debugger / SWD Port ------------------------------------------
   Serial Wire Debug interface signals for ST-Link flashing and debugging.
   SWDIO: Serial Wire Data Input/Output (PA13).
   SWCLK: Serial Wire Clock (PA14).
-----------------------------------------------------------------------------*/

#define MC_SWDIO_PORT                  GPIOA
#define MC_SWDIO_PIN                   GPIO_PIN_13
#define MC_SWCLK_PORT                  GPIOA
#define MC_SWCLK_PIN                   GPIO_PIN_14
