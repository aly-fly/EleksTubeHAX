/*
 * Author: Aljaz Ogrin
 * Project: Alternative firmware for EleksTube IPS clock
 * Hardware: ESP32
 * File description: Global configuration for the complete project
 *   Should only need editing to add a new harware version of the clock
 *   User configuration is located in "_USER_DEFINES.h"
 */

#pragma once

#ifndef GLOBAL_DEFINES_H_
#define GLOBAL_DEFINES_H_

#include <Arduino.h>
#include <stdint.h>
#include "_USER_DEFINES.h"

// ************* Web setup portal build (-D WEB_SETUP_PORTAL, enabled for all clocks in platformio.ini [env]) *************
// WiFi + MQTT broker are entered on a setup web page, the rest is controlled from Home Assistant.
// So these settings of _USER_DEFINES.h are not used (or fixed) in this build:
#ifdef WEB_SETUP_PORTAL
#undef WIFI_USE_WPS       // WiFi is set up on the web page (no WPS, no hard coded WiFi credentials)
#undef MQTT_PLAIN_ENABLED // This build is for Home Assistant only
#ifndef MQTT_HOME_ASSISTANT
#define MQTT_HOME_ASSISTANT
#endif
// Save changed settings 5 seconds after the last Home Assistant change (60 s in the other builds loses changes on a quick power cycle).
#undef MQTT_SAVE_PREFERENCES_AFTER_SEC
#define MQTT_SAVE_PREFERENCES_AFTER_SEC 5
// Night dimming and automatic timezone are always compiled in, they can be switched on/off from Home Assistant.
#ifndef DIMMING
#define DIMMING
#endif
#ifndef NIGHT_TIME
#define NIGHT_TIME 22 // default start of the night (hour), changeable in Home Assistant
#endif
#ifndef DAY_TIME
#define DAY_TIME 7 // default end of the night (hour), changeable in Home Assistant
#endif
#ifndef BACKLIGHT_DIMMED_INTENSITY
#define BACKLIGHT_DIMMED_INTENSITY 1 // 0..7
#endif
#ifndef TFT_DIMMED_INTENSITY
#define TFT_DIMMED_INTENSITY 20 // 0..255
#endif
#ifndef GEOLOCATION_ENABLED
#define GEOLOCATION_ENABLED
#endif
#if !defined(GEOLOCATION_PROVIDER_IPAPI) && !defined(GEOLOCATION_PROVIDER_ABSTRACTAPI) && !defined(GEOLOCATION_PROVIDER_IPGEOLOCATION)
#define GEOLOCATION_PROVIDER_IPAPI
#endif
#ifndef GEOLOCATION_API_KEY
#define GEOLOCATION_API_KEY "not_needed_for_ip-api.com"
#endif
#endif // WEB_SETUP_PORTAL

// The countdown mode is started from Home Assistant, so it needs the Home Assistant MQTT client.
#if defined(COUNTDOWN_MODE) && !defined(MQTT_HOME_ASSISTANT)
#error "COUNTDOWN_MODE needs MQTT_HOME_ASSISTANT (or the web setup build, which always enables it)."
#endif

#define VALUE(string) #string
#define TO_LITERAL(string) VALUE(string)

// ************* Type of the clock hardware  *************
// Do not uncomment, set by platform.ini file.
// Only usefull for local builds to see the active #ifdef code parts highlighted.
// #define HARDWARE_ELEKSTUBE_CLOCK         // Original EleksTube IPS clocks with 4MB flash
// #define HARDWARE_ELEKSTUBE_GEN2_CLOCK    // Original EleksTube clock Gen2.1 (EleksTube IPS Classic Edition/Pro/PR1/PR2, ESP32 Pico D4 Chip)
// #define HARDWARE_SI_HAI_CLOCK            // Si Hai copy of the clock
// #define HARDWARE_XUNFENG_CLOCK           // Xunfeng copy of the clock (with ESP32-S2 Wroom)
// #define HARDWARE_NOVELLIFE_CLOCK         // NovelLife clocks
// #define HARDWARE_PUNKCYBER_CLOCK         // PunkCyber / RGB Glow tube / PCBway clocks
// #define HARDWARE_IPSTUBE_CLOCK           // Clocks with 8MB flash on PCB (like the IPSTube model H401 and H402)
// #define HARDWARE_MARVELTUBES_CLOCK       // MarvelTubes clock with 16MB flash on PCB
// #define HARDWARE_MARVELTUBESMINI_CLOCK   // MarvelTubes Mini clock with 4MB flash on PCB and ESP C3 Mini
// #define HARDWARE_DESIGN_CLOCK            // D-Esign clock with ESP32 WROOM-32, small ST7735 80x160 displays, direct GPIO CS lines
// #define HARDWARE_BEFUNS_CLOCK            // BeFunS HG6 clock with PCB marking "F-V2024-V6.2" (ESP32-D0WD, 8MB flash, small 80x160 displays, direct GPIO CS lines)
// #define HARDWARE_NEXTUBE_CLOCK           // Rotrics Nextube clock with ESP32-WROVER-E (16MB flash), small ST7735 80x160 displays, direct GPIO CS lines, touch pads

// ************* ESP32-S3 IPSTube variant *************
// The IPSTUBE_GEN3 PlatformIO environment passes -DIPSTUBE_GEN3. That board is an
// ESP32-S3 with a different pinout than the classic-ESP32 IPSTube. When the flag
// is set we still use the HARDWARE_IPSTUBE_CLOCK code paths but override the pins.
#ifdef IPSTUBE_GEN3
#ifndef HARDWARE_IPSTUBE_CLOCK
#define HARDWARE_IPSTUBE_CLOCK
#endif
#endif // IPSTUBE_GEN3

#ifdef HARDWARE_PUNKCYBER_CLOCK
// Everything else is the same, except digits are swapped from left to right.
#define HARDWARE_ELEKSTUBE_CLOCK
#endif // #ifdef HARDWARE_PUNKCYBER_CLOCK

// ************* Version Infomation  *************
#define FIRMWARE_VERSION TO_LITERAL(BUILDVER)
#define SAVED_CONFIG_NAMESPACE "configs"

// ************ WiFi advanced config *********************
#define ESP_WPS_MODE WPS_TYPE_PBC
#define ESP_MANUFACTURER "ESPRESSIF"
#define ESP_MODEL_NUMBER "ESP32"
#define ESP_MODEL_NAME "IPS clock"

#ifndef CONFIG_ESP32_WIFI_NVS_ENABLED
#define CONFIG_ESP32_WIFI_NVS_ENABLED 1 // Force NVS usage for WiFi driver
#endif                                  // CONFIG_ESP32_WIFI_NVS_ENABLED

// ************ MQTT config *********************
#define MQTT_RECONNECT_WAIT_SEC 30      // How long to wait between retries to connect to broker
#define MQTT_REPORT_STATUS_EVERY_SEC 15 // How often report status to MQTT Broker

// ************ Backlight config *********************
#define DEFAULT_BL_RAINBOW_DURATION_SEC 8

// ************ Hardware definitions *********************

// Disable all warnings from the TFT_eSPI lib
#define DISABLE_ALL_LIBRARY_WARNINGS

// Common indexing scheme, used to identify the digit
#define NUM_DIGITS (6)
#if defined(HARDWARE_PUNKCYBER_CLOCK) || defined(HARDWARE_XUNFENG_CLOCK)
#define SECONDS_ONES (5)
#define SECONDS_TENS (4)
#define MINUTES_ONES (3)
#define MINUTES_TENS (2)
#define HOURS_ONES (1)
#define HOURS_TENS (0)
#else
#define SECONDS_ONES (0)
#define SECONDS_TENS (1)
#define MINUTES_ONES (2)
#define MINUTES_TENS (3)
#define HOURS_ONES (4)
#define HOURS_TENS (5)
#endif // if defined(HARDWARE_PUNKCYBER_CLOCK) || defined(HARDWARE_XUNFENG_CLOCK)

#define SECONDS_ONES_MAP (0x01 << SECONDS_ONES)
#define SECONDS_TENS_MAP (0x01 << SECONDS_TENS)
#define MINUTES_ONES_MAP (0x01 << MINUTES_ONES)
#define MINUTES_TENS_MAP (0x01 << MINUTES_TENS)
#define HOURS_ONES_MAP (0x01 << HOURS_ONES)
#define HOURS_TENS_MAP (0x01 << HOURS_TENS)

// ************* Chip Select method define *************
// Set CS_DIRECT_GPIO for all hardware variants that control each display CS line directly via GPIO
// (as opposed to using a 74HC595 shift register or I/O expander).
// Must be defined BEFORE the ACTIVATEDISPLAYS / DIGIT_CS_ACTIVE_LEVEL blocks below that depend on it!
#if defined(HARDWARE_IPSTUBE_CLOCK) || defined(HARDWARE_MARVELTUBES_CLOCK) || defined(HARDWARE_MARVELTUBES_GEN2_CLOCK) || defined(HARDWARE_DESIGN_CLOCK) || defined(HARDWARE_BEFUNS_CLOCK) || defined(HARDWARE_NEXTUBE_CLOCK)
#define CS_DIRECT_GPIO
#endif

// ************* General display size define *************
// Set DISPLAY_SMALL for all hardware variants that use the small 80x160 ST7735 displays.
// Used in main.cpp to select appropriate font sizes and layout for the smaller screens.
#if defined(HARDWARE_MARVELTUBESMINI_CLOCK) || defined(HARDWARE_DESIGN_CLOCK) || defined(HARDWARE_BEFUNS_CLOCK) || defined(HARDWARE_NEXTUBE_CLOCK)
#define DISPLAY_SMALL
#endif

// Define the activate and deactivate state for the display power transistor and how the dimming value is calculated.
#ifndef CS_DIRECT_GPIO            // for all clocks, except IPSTube, MarvelTubes and D-Esign
#define ACTIVATEDISPLAYS HIGH     // Activate is HIGH
#define DEACTIVATEDISPLAYS LOW    // Deactivate is LOW
#define CALCDIMVALUE(x) (x)       // Dimming value is directly used for software dimming
#else                             // IPSTube keeps LOW active for display power
#define ACTIVATEDISPLAYS LOW      // Activate is LOW for the IPSTube
#define DEACTIVATEDISPLAYS HIGH   // Deactivate is HIGH for the IPSTube
#define CALCDIMVALUE(x) (255 - x) // Dimming value is "inverted" for hardware dimming for IPSTube
#endif

#ifdef CS_DIRECT_GPIO
#define DIGIT_CS_ACTIVE_LEVEL LOW
#define DIGIT_CS_INACTIVE_LEVEL HIGH
#else
#define DIGIT_CS_ACTIVE_LEVEL HIGH
#define DIGIT_CS_INACTIVE_LEVEL LOW
#endif

/************************
 *    EleksTube IPS     *
 ************************/
#ifdef HARDWARE_ELEKSTUBE_CLOCK
#define DEVICE_NAME "EleksTube"
#define DEVICE_MANUFACTURER "EleksMaker"
#define DEVICE_MODEL "EleksTube IPS Tube Clock"
#define DEVICE_HW_VERSION "6.1.11"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (12)
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!).
#define BUTTON_LEFT_PIN (33)
#define BUTTON_MODE_PIN (32)
#define BUTTON_RIGHT_PIN (35)
#define BUTTON_POWER_PIN (34)

// I2C to DS3231 RTC.
#define RTC_SCL_PIN (22)
#define RTC_SDA_PIN (21)

// Chip Select shift register, to select the display.
#define CSSR_DATA_PIN (14)
#define CSSR_CLOCK_PIN (16)
#define CSSR_LATCH_PIN (17)

// SPI to displays is defined User_Setup.h file.
// Look for TFT_MOSI, TFT_SCLK, TFT_CS, TFT_DC, and TFT_RST defines.

// Power for all TFT displays are grounded through a MOSFET so they can all be turned off.
// Active HIGH.
#define TFT_ENABLE_PIN (27)

// Configure library \TFT_eSPI\User_Setup.h: ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240
#define CGRAM_OFFSET // Library will add offsets required
#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin
#define TFT_MOSI 23
#define TFT_SCLK 18
// #define TFT_CS -1  // Not connected
#define TFT_DC 25  // Data Command, aka Register Select or RS
#define TFT_RST 26 // Connect reset to ensure display initialises

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH, 96 characters
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts

#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason....

#define SPI_FREQUENCY 40000000

/*
 * Force the TFT_eSPI library to not over-write all this:
 */
#define USER_SETUP_LOADED
#endif // #ifdef HARDWARE_ELEKSTUBE_CLOCK

/*************************
 *    EleksTube Gen2     *
 *************************/
#ifdef HARDWARE_ELEKSTUBE_GEN2_CLOCK
#define DEVICE_NAME "EleksTubeG2"
#define DEVICE_MANUFACTURER "EleksMaker"
#define DEVICE_MODEL "EleksTube IPS Tube Clock - Gen2"
#define DEVICE_HW_VERSION "Gen2"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (12)
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!)
#define BUTTON_LEFT_PIN (33)
#define BUTTON_MODE_PIN (32)
#define BUTTON_RIGHT_PIN (35)
#define BUTTON_POWER_PIN (34)

// I2C to DS3231 RTC.
#define RTC_SCL_PIN (22)
#define RTC_SDA_PIN (21)

// Chip Select shift register, to select the display.
#define CSSR_DATA_PIN (14)
#define CSSR_CLOCK_PIN (9)
#define CSSR_LATCH_PIN (10)

// SPI to displays is defined User_Setup.h file.
// Look for TFT_MOSI, TFT_SCLK, TFT_CS, TFT_DC, and TFT_RST defines.

// Power for all TFT displays are grounded through a MOSFET so they can all be turned off.
// Active HIGH.
#define TFT_ENABLE_PIN (27)

// Configure library \TFT_eSPI\User_Setup.h: ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240
#define CGRAM_OFFSET // Library will add offsets required
#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin
#define TFT_MOSI 23
#define TFT_SCLK 18
// #define TFT_CS -1  // Not connected
#define TFT_DC 25  // Data Command, aka Register Select or RS
#define TFT_RST 26 // Connect reset to ensure display initialises

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH, 96 characters
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts

#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason....

#define SPI_FREQUENCY 40000000

/*
 * Force the TFT_eSPI library to not over-write all this:
 */
#define USER_SETUP_LOADED
#endif // #ifdef HARDWARE_ELEKSTUBE_GEN2_CLOCK

/************************
 *    IPSTube Clone     *
 ************************/
#ifdef HARDWARE_IPSTUBE_CLOCK
#ifdef IPSTUBE_GEN3
#define DEVICE_NAME "IPSTube-Gen3" // Dashes, not spaces: stays a valid hostname after the sanitizing in main.cpp
#define DEVICE_MODEL "IPSTube Gen3 Clock"
#else
#define DEVICE_NAME "IPSTube"
#define DEVICE_MODEL "IPSTube Tube Clock"
#endif
#define DEVICE_MANUFACTURER "IPSTube"
#define DEVICE_HW_VERSION "H401/H402"

// WS2812 (or compatible) LEDs on the back of the display modules.
#ifdef IPSTUBE_GEN3
#define BACKLIGHTS_PIN (GPIO_NUM_42) // S3: WS2812 data on GPIO42
#else
#define BACKLIGHTS_PIN (GPIO_NUM_5) // pin 35 is GPIO5
#endif

// ATTENTION: Some IPSTube clocks has a LED stripe on the bottom of the clock! SOME NOT!
// Define HARDWAREMOD_IPSTUBE_CLOCK_WITH_LED_STRIPE in platformio.ini if present!
#ifdef HARDWAREMOD_IPSTUBE_CLOCK_WITH_LED_STRIPE
#define NUM_BACKLIGHT_LEDS (34) // 6 LEDs on the bottom of every LCD + 28 LEDs in a stripe on the bottom of the clock = 34 LEDs in total.
#else
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD. For IPSTube clock without LED stripe.
#endif                         // #ifdef HARDWAREMOD_IPSTUBE_CLOCK_WITH_LED_STRIPE

// Only one Button on IPSTube clocks!
#define ONE_BUTTON_ONLY_MENU

// Set the other pins, to pins, which should always be in a defined, non changing state like Always HIGH or Always LOW!
// Pin 3 = VDD3P3 = 3.3V analog power supply = Always LOW on this board
#ifdef ONE_BUTTON_ONLY_MENU
#define BUTTON_MODE_PIN (GPIO_NUM_0) // Only ONE Button on the back of the clock - pin 23 is GPIO0 = BOOT Button
#else
#define BUTTON_LEFT_PIN (3)
#define BUTTON_RIGHT_PIN (3)
#define BUTTON_POWER_PIN (3)
#define BUTTON_MODE_PIN (GPIO_NUM_0) // Only ONE Button on the back of the clock - pin 23 is GPIO0 = BOOT Button
#endif

// 3-wire to DS1302 RTC.
#ifdef IPSTUBE_GEN3
// The S3 IPSTube has no DS1302 and keeps time via NTP only: Clock.cpp uses the "no RTC" code path
// for IPSTUBE_GEN3, so these pins are not used. They are only kept as valid placeholder S3 GPIOs.
#define DS1302_SCLK (GPIO_NUM_40)
#define DS1302_IO   (GPIO_NUM_41)
#define DS1302_CE   (GPIO_NUM_39)
#else
#define DS1302_SCLK (GPIO_NUM_22) // pin 39 is GPIO22
#define DS1302_IO (GPIO_NUM_19)   // pin 38 is GPIO19
#define DS1302_CE (GPIO_NUM_21)   // pin 42 is GPIO21
#endif

// All IPSTubes has the LCDs pins VCC power (LED Anode) and VDD (Power Supply for Analog) connected to the VCC (3.3V) and Ground to Ground (PCB), so the displays are Always-On!
// EXCEPT: The Q1 transistor is present!
// Then the GPIO4 pin is connected to the transistor and Ground of the LCDs is running through the transistor, so the LCDs can be turned on and off AND dimmed!
#ifdef IPSTUBE_GEN3
#define TFT_ENABLE_PIN (GPIO_NUM_9) // S3: display backlight/enable on GPIO9 (active low, PWM)
#else
#define TFT_ENABLE_PIN (GPIO_NUM_4) // pin 24 is GPIO4
#endif
// If transistor is present and we want hardware dimming, we need to choose a PWM channel for this, can always be defined, even if not used.
#define TFT_PWM_CHANNEL 0 // Use PWM channel 0 for TFT dimming

// Skip reinitialization.
// This feature is only for IPSTube clocks by now!!! Can also be used on other clocks, but not tested yet!
// Always skip reinitialization for IPSTube clocks, because the displays are either always on (versions without Q1 transistor)
// and a reinit just shows strange patterns on the displays and forces an unnecessary redraw of the clock digits.
// or seems to don't need a reinit (with Q1) -> this is an assumption, because the display came back on after a few hours without problems.
// NOTE: If this causes wake up issues for you, disable it by commenting the following line out and go back to full reinit after display power off
#define TFT_SKIP_REINIT

// Hardware dimming!
// This feature is only supported by IPSTube clocks by now!!!
// DON'T USE IT WITH OTHER CLOCKS! IT MAY DAMAGE YOUR CLOCK!

// In case you have an IPSTube clock that does not support hardware dimming because of missing Q1 transistor:
// This will NOT damage your clock, but the dimming of the displays will be totally disabled! Also the LCD power switch will not work!
// If you notice, that the night time dimming or manual dimming does not work, you will have a clock without the Q1 transistor.
// and you can/should comment the following line out to get back to the software dimming!

#ifndef HARDWAREMOD_IPSTUBE_CLOCK_WITHOUT_DIMMING_TRANSISTOR
// Comment the next line out, to DISABLE hardware dimming with TFT_ENABLE_PIN.
// For older IPStube devices (<06/2024) only
#define DIM_WITH_ENABLE_PIN_PWM
#define DIM_SKIP_SOFTWARE_ALPHA // Hardware handles dimming; skip software alpha blending in image loader
#endif

// NOTE: If NIGTHTIME_DIMMING is enabled:
//  For the main LCDs: The dimming will be set to the hard coded value TFT_DIMMED_INTENSITY in the given time period EVERY HOUR beginning at NIGHT_TIME
//     and will set back to the maximum brightness at DAY_TIME...Disable DIMMING if you want to use the manual set dimming value all the time.
//  For the backlight dimming: The dimming will ALWAYS stay to the hard coded value BACKLIGHT_DIMMED_INTENSITY in the given night time period!
//     The check for it is done and the value is apply every loop...Disable DIMMING if you want to use the manual set dimming value all the time.

// TODO: Store the dimming values and dimming times in the NVS partition to keep the last dimming value and not use the hard coded values,
//     make the times and values adjustable in the menu and/or via MQTT for both main and backlight dimming.

// Configure library \TFT_eSPI\User_Setup.h, ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers

#define TFT_WIDTH 135
#define TFT_HEIGHT 240

// The 135x240 ST7789(VW) panels sit at an offset inside the controller's
// 240x320 RAM, so the CGRAM offset is REQUIRED on the S3 or content lands
// off-screen (looks blank).
#ifdef IPSTUBE_GEN3
#define CGRAM_OFFSET // Library will add offsets required
#endif
// #define CGRAM_OFFSET // Library will add offsets required
#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin

#define TFT_MISO -1            // No MISO
#ifdef IPSTUBE_GEN3
#define TFT_MOSI (GPIO_NUM_6)  // S3: SDA / MOSI
#define TFT_SCLK (GPIO_NUM_7)  // S3: SCL / SCLK
#define TFT_CS (-1)            // CS handled per-digit in ChipSelect.cpp
#define TFT_DC (GPIO_NUM_5)    // S3: DC / RS
#define TFT_RST (GPIO_NUM_4)   // S3: shared reset
#else
#define TFT_MOSI (GPIO_NUM_32) // pin 12 is GPIO32
#define TFT_SCLK (GPIO_NUM_33) // pin 13 is GPIO33

#define TFT_CS (-1)           // MUST be -1 for IPSTube clocks -> chipselect class does the magic also without a shift register
#define TFT_DC (GPIO_NUM_25)  // pin 14 is GPIO25 - Data Command, aka Register Select or RS
#define TFT_RST (GPIO_NUM_26) // pin 15 is GPIO26 - Connect reset to ensure display initialises
#endif

#define TOUCH_CS -1 // No Touch

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH, 96 characters
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7 segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts

#define SMOOTH_FONT

#define SPI_FREQUENCY 40000000

#define SPI_READ_FREQUENCY 20000000

// Definitions for PWM frequency and resolution for TFT dimming.
#define TFT_PWM_FREQ 20000   // PWM frequency for TFT dimming (Hz)
#define TFT_PWM_RESOLUTION 8 // PWM resolution for TFT dimming (bits)

/*
 * Force the TFT_eSPI library to not over-write all this:
 */
#define USER_SETUP_LOADED
#endif // #ifdef HARDWARE_IPSTUBE_CLOCK

/*************************
 *    NovelLife Clone    *
 *************************/
#ifdef HARDWARE_NOVELLIFE_CLOCK
#define DEVICE_NAME "NovelLife"
#define DEVICE_MANUFACTURER "NovelLife"
#define DEVICE_MODEL "NovelLife SE Tube Clock"
#define DEVICE_HW_VERSION "1.0"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (GPIO_NUM_12)
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD.

// No Buttons on SE version!!!
// Set to pins, which should always be HIGH!
#define BUTTON_LEFT_PIN (GPIO_NUM_3)  // pin 3 = VDD3P3 = 3.3V analog power supply = Always HIGH on this board
#define BUTTON_MODE_PIN (GPIO_NUM_3)  // pin 3 = VDD3P3 = 3.3V analog power supply = Always HIGH on this board
#define BUTTON_RIGHT_PIN (GPIO_NUM_3) // pin 3 = VDD3P3 = 3.3V analog power supply = Always HIGH on this board
#define BUTTON_POWER_PIN (GPIO_NUM_3) // pin 3 = VDD3P3 = 3.3V analog power supply = Always HIGH on this board

// Pins ADPS interupt.
#define GESTURE_SENSOR_INPUT_PIN (GPIO_NUM_5) // -> Interrupt pin from ADPS9960 gesture sensor

// Pin for the active buzzer.
#define BUZZER_PIN (GPIO_NUM_19) // Buzzer pin, active HIGH, use with PWM

// Pin for the microphone.
#define MIC_PIN (GPIO_NUM_35) // pin for the microphone -> over OP-AMP SK06

// Second I2C to R8025T RTC.
#define RTC_SCL_PIN (GPIO_NUM_32)
#define RTC_SDA_PIN (GPIO_NUM_33)

// Chip Select shift register, to select the display.
#define CSSR_DATA_PIN (GPIO_NUM_14)
#define CSSR_CLOCK_PIN (GPIO_NUM_13) // SHcp changed from IO16 in original EleksTube
#define CSSR_LATCH_PIN (GPIO_NUM_15) // STcp was IO17 in original EleksTube

// Power (VCC) and LEDA (TFT backlight) for all TFT displays are running through a MOSFET (S12 on the PCB).
// The MOSFET is controlled by GPIO4 pin, so the displays can all be turned off/on but no hardware dimming.
#define TFT_ENABLE_PIN (GPIO_NUM_4) // pin for the TFT displays backlight

// Configure library \TFT_eSPI\User_Setup.h, ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240

// SPI to displays.
#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin
#define TFT_MISO -1  // No MISO

#define TFT_MOSI (GPIO_NUM_23)
#define TFT_SCLK (GPIO_NUM_18)
#define TFT_CS -1             // Not connected -> via shift register
#define TFT_DC (GPIO_NUM_25)  // Data Command, aka Register Select or RS
#define TFT_RST (GPIO_NUM_26) // Connect reset to ensure display initialises

#define CGRAM_OFFSET // Library will add offsets required

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH, 96 characters
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts
#define SMOOTH_FONT

#define SPI_FREQUENCY 40000000 // 40MHz SPI speed

/*
 * Force the TFT_eSPI library to not over-write all this:
 */
#define USER_SETUP_LOADED
#endif // #ifdef HARDWARE_NOVELLIFE_CLOCK

/*************************
 *    PunkCyber Clone    *
 *************************/
#ifdef HARDWARE_PUNKCYBER_CLOCK
#undef DEVICE_NAME
#undef DEVICE_MANUFACTURER
#undef DEVICE_MODEL
#undef DEVICE_HW_VERSION

#define DEVICE_NAME "PunkCyber"
#define DEVICE_MANUFACTURER "PunkCyber"
#define DEVICE_MODEL "PunkCyber IPS Tube Clock"
#define DEVICE_HW_VERSION "1.0"
#endif // #ifdef HARDWARE_PUNKCYBER_CLOCK

/***********************
 *    Si Hai Clone     *
 ***********************/
#ifdef HARDWARE_SI_HAI_CLOCK
#define DEVICE_NAME "SiHai"
#define DEVICE_MANUFACTURER "Si Hai"
#define DEVICE_MODEL "Si Hai IPS Tube Clock"
#define DEVICE_HW_VERSION "1.0"

// #define ONE_WIRE_BUS_PIN (xx)  // DS18B20 connected to GPIOxx; comment this line if sensor is not connected

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (32)
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!).
#define BUTTON_LEFT_PIN (35)
#define BUTTON_MODE_PIN (34)
#define BUTTON_RIGHT_PIN (39)
#define BUTTON_POWER_PIN (36)

// 3-wire to DS1302 RTC.
#define DS1302_SCLK (33)
#define DS1302_IO (25)
#define DS1302_CE (26)

// Chip Select shift register, to select the display.
#define CSSR_DATA_PIN (4)
#define CSSR_CLOCK_PIN (22)
#define CSSR_LATCH_PIN (21)

// SPI to displays.
// Backlight for all TFT displays are powered through a MOSFET so they can all be turned off.
// Active HIGH.
#define TFT_ENABLE_PIN (2)

// Configure library \TFT_eSPI\User_Setup.h, ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240
#define CGRAM_OFFSET // Library will add offsets required
#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin
#define TFT_MOSI 19
#define TFT_SCLK 18
#define TFT_CS -1  // Not connected
#define TFT_DC 16  // Data Command, aka Register Select or RS
#define TFT_RST 23 // Connect reset to ensure display initialises

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH, 96 characters
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts

#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason....

#define SPI_FREQUENCY 40000000

/*
 * Force the TFT_eSPI library to not over-write all this:
 */
#define USER_SETUP_LOADED
#endif // #ifdef HARDWARE_SI_HAI_CLOCK

/*************************
 *    Xunfeng Clone      *
 *************************/
#ifdef HARDWARE_XUNFENG_CLOCK
// uses ESP32-S2-WROOM module

#define DEVICE_NAME "Xunfeng"
#define DEVICE_MANUFACTURER "Xunfeng"
#define DEVICE_MODEL "Xunfeng IPS Tube Clock"
#define DEVICE_HW_VERSION "1.0"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (GPIO_NUM_38)
#define NUM_BACKLIGHT_LEDS 6 // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!) -> don't set intenal pull-ups!
#define BUTTON_LEFT_PIN (GPIO_NUM_7)
#define BUTTON_MODE_PIN (GPIO_NUM_6)
#define BUTTON_RIGHT_PIN (GPIO_NUM_5)
#define BUTTON_POWER_PIN (GPIO_NUM_4)

// I2C to DS3231 RTC.
#define RTC_SCL_PIN (GPIO_NUM_33)
#define RTC_SDA_PIN (GPIO_NUM_34)

// Chip Select shift register, to select the display
#define CSSR_DATA_PIN (GPIO_NUM_13)
#define CSSR_CLOCK_PIN (GPIO_NUM_16)
#define CSSR_LATCH_PIN (GPIO_NUM_15)

// Power for all TFT displays are grounded through a MOSFET so they can all be turned off.
// Active HIGH.
#define TFT_ENABLE_PIN (GPIO_NUM_21)

// configure library \TFT_eSPI\User_Setup.h
// ST7789 135 x 240 display with no chip select line
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240
#define CGRAM_OFFSET // Library will add offsets required

// SPI to displays
#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin
#define TFT_MISO -1
#define TFT_MOSI (GPIO_NUM_9)
#define TFT_SCLK (GPIO_NUM_10)
// #define TFT_CS -1     // Not connected -> via shift register
#define TFT_DC (GPIO_NUM_11)  // Data Command, aka Register Select or RS
#define TFT_RST (GPIO_NUM_12) // Connect reset to ensure display initialises

// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~3534 bytes in FLASH, 96 characters
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7 segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts
#define SMOOTH_FONT

#define SPI_FREQUENCY 40000000

// To make the TFT_eSPI library not over-write all this with its default settings:
#define USER_SETUP_LOADED

#endif // HARDWARE_XUNFENG_CLOCK

/**************************
 *    MarvelTubes Clone   *
 **************************/
#ifdef HARDWARE_MARVELTUBES_CLOCK
#define DEVICE_NAME "MarvelTubes"
#define DEVICE_MANUFACTURER "MarvelTubes"
#define DEVICE_MODEL "MarvelTubes IPS Tube Clock"
#define DEVICE_HW_VERSION "1.0"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (38)    // controls the WS2812B LEDs
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!).
#define BUTTON_LEFT_PIN (13)  // Style/Left button
#define BUTTON_MODE_PIN (12)  // Menu/Mode button
#define BUTTON_RIGHT_PIN (11) // Time/Right button
#define BUTTON_POWER_PIN (10) // Alarm/Power button

// RTC UNKWONN TYPE! I2C bus! 5609 HDN2mY - ECS-RTC-3225-5609 clone -> I2C ID 0x32 -> RX8025T compatible -> modified driver is working
#define RTC_SCL_PIN (20)
#define RTC_SDA_PIN (21)

// Power for TFT displays backlight (LEDA) through a MOSFET - so they can all be dimmed and turned on/off.
// Active is LOW for this clock!
#define TFT_ENABLE_PIN (19)

#define TFT_PWM_CHANNEL 0 // Use PWM channel 0 for TFT dimming

#define DIM_WITH_ENABLE_PIN_PWM // Enable hardware dimming with TFT_ENABLE_PIN
#define DIM_SKIP_SOFTWARE_ALPHA // Hardware handles dimming; skip software alpha blending in image loader

// Configure library \TFT_eSPI\User_Setup.h: ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240
#define CGRAM_OFFSET // Library will add offsets required

// S2 workaround -> S2 needs a fake MISO and CS pin defined, to avoid that the TFT_eSPI library initializes the default FSPI stuff and takes other pins!
// #define TFT_SDA_READ // -> S2 needs this disabled, otherwise the fake MISO pin is not working as expected!
#define TFT_MISO (45) // Fake MISO pin for S2 workaround -> Input pin only, not connected to anything

#define TFT_MOSI (40) // SPI Data
#define TFT_SCLK (39) // SPI Clock
#define TFT_CS (46)   // Fake CS pin for S2 workaround -> Input pin only, not connected to anything -> we use direct GPIOs for CS later
#define TFT_DC (41)   // SPI Data Command, aka Register Select or RS
#define TFT_RST (42)  // SPI Reset

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~353
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts
#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason....

// only working at 20MHz
#define SPI_FREQUENCY 20000000

// Definitions for PWM frequency and resolution for TFT dimming.
#define TFT_PWM_FREQ 20000   // PWM frequency for TFT dimming (Hz)
#define TFT_PWM_RESOLUTION 8 // PWM resolution for TFT dimming (bits)

// Force the TFT_eSPI library to not over-write all this
#define USER_SETUP_LOADED

#endif // #ifdef HARDWARE_MARVELTUBES_CLOCK

/*******************************
 *    MarvelTubes Gen2 Clone   *
 *******************************/
#ifdef HARDWARE_MARVELTUBES_GEN2_CLOCK
#define DEVICE_NAME "MarvelTubesG2"
#define DEVICE_MANUFACTURER "MarvelTubes"
#define DEVICE_MODEL "MarvelTubes IPS Tube Clock - Gen2"
#define DEVICE_HW_VERSION "1.0"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (4)    // controls the WS2812B LEDs
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!).
#define BUTTON_LEFT_PIN (35)  // Style/Left button
#define BUTTON_MODE_PIN (34)  // Menu/Mode button
#define BUTTON_RIGHT_PIN (39) // Time/Right button
#define BUTTON_POWER_PIN (36) // Alarm/Power button

// No RTC or backup battery on MarvelTubes Gen2!
#define RTC_SCL_PIN (-1)
#define RTC_SDA_PIN (-1)

// Power for TFT displays backlight (LEDA) through a MOSFET - so they can all be dimmed and turned on/off.
// Active is LOW for this clock!
#define TFT_ENABLE_PIN (26)

#define TFT_PWM_CHANNEL 0 // Use PWM channel 0 for TFT dimming

#define DIM_WITH_ENABLE_PIN_PWM // Enable hardware dimming with TFT_ENABLE_PIN
#define DIM_SKIP_SOFTWARE_ALPHA // Hardware handles dimming; skip software alpha blending in image loader

// Configure library \TFT_eSPI\User_Setup.h: ST7789 135 x 240 display with no chip select line.
#define ST7789_DRIVER // Configure all registers
#define TFT_WIDTH 135
#define TFT_HEIGHT 240
#define CGRAM_OFFSET // Library will add offsets required


#define TFT_SDA_READ // Read and write on the MOSI/SDA pin, no separate MISO pin
#define TFT_MOSI (18) // SPI Data
#define TFT_SCLK (16) // SPI Clock
#define TFT_CS (-1)   // Not connected -> we use direct GPIOs for CS later
#define TFT_DC (21)   // SPI Data Command, aka Register Select or RS
#define TFT_RST (23)  // SPI Reset

// Fonts to load for TFT.
// #define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~353
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts
#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason....

// only working at 20MHz
#define SPI_FREQUENCY 20000000

// Definitions for PWM frequency and resolution for TFT dimming.
#define TFT_PWM_FREQ 20000   // PWM frequency for TFT dimming (Hz)
#define TFT_PWM_RESOLUTION 8 // PWM resolution for TFT dimming (bits)

// Force the TFT_eSPI library to not over-write all this
#define USER_SETUP_LOADED

#endif // #ifdef HARDWARE_MARVELTUBES_GEN2_CLOCK

/*******************************
 *    MarvelTubes Mini clone   *
 *******************************/
#ifdef HARDWARE_MARVELTUBESMINI_CLOCK
#define DEVICE_NAME "MarvelTubes Mini"
#define DEVICE_MANUFACTURER "MarvelTubes"
#define DEVICE_MODEL "MarvelTubes Mini IPS Tube Clock"
#define DEVICE_HW_VERSION "1.0"

// WS2812 (or compatible) LEDs on the back of the display modules.
#define BACKLIGHTS_PIN (6)     // controls the WS2812B LEDs on the LCDs breakout board
#define NUM_BACKLIGHT_LEDS (6) // 6 LEDs, one each on the back of every LCD

// Buttons, active low, externally pulled up (with actual resistors!).
#define BUTTON_LEFT_PIN (9)  // Style/Left button
#define BUTTON_MODE_PIN (0)  // Menu/Mode button
#define BUTTON_RIGHT_PIN (1) // Time/Right button
#define BUTTON_POWER_PIN (2) // Alarm/Power button

// Pin for the active buzzer. -> Not implemented! -> GPIO is used as fake for C3 workaround in TFT_eSPI library, to avoid that the library initializes the default FSPI stuff and takes other pins!
// #define BUZZER_PIN (5) // Buzzer pin, active HIGH, use with PWM

// Chip Select -> over IO Expander! No Shift Register! -> extra class defined!
#define CSSR_DATA_PIN (-1)
#define CSSR_CLOCK_PIN (-1)
#define CSSR_LATCH_PIN (-1)

// No RTC on MarvelTubes Mini!
// Soldering pads for RTC are present on the PCB, but no RTC ot battery holder is included in the kit.
// It would be possible to solder and connect one via the I2C bus!
// But not tested yet, so just set to -1 for now
#define RTC_SCL_PIN (-1)
#define RTC_SDA_PIN (-1)

// instead we use the I2C bus for the IO expander, which controls the TFT power (and dimming?) and the CSs
// so we need to define the I2C pins for it:
#define I2C_SCL_PIN (4)
#define I2C_SDA_PIN (3)

// Power for TFT displays backlight (LEDA) through a MOSFET - so they can all be dimmed and turned on/off.
// Controlled via the IO expander on the I2C bus! Dimming is also handled via the IO expander
// so no direct PWM pin for dimming on the main board! -> extra class defined to control the TFT power and dimming via the IO expander!
#define TFT_ENABLE_PIN (-1)

// Dimming is handled via the IO expander on the I2C bus — not via PWM and not via software alpha blending.
// DIM_SKIP_SOFTWARE_ALPHA tells the image loader to skip alpha blending, just like for IPSTube/MarvelTubes.
// DIM_WITH_ENABLE_PIN_PWM is intentionally NOT defined here: the Mini has no PWM pin, so no ledc init is needed.
#define DIM_SKIP_SOFTWARE_ALPHA

// Configure library \TFT_eSPI\User_Setup.h: ST7735 80 x 160 display with no chip select line.
#define ST7735_DRIVER         // Configure all registers
#define ST7735_GREENTAB160x80 // 80x160 panel → correct offsets (colstart=26, rowstart=1)
#define TFT_WIDTH 80
#define TFT_HEIGHT 160
#define CGRAM_OFFSET // Library will add offsets required

#define TFT_SKIP_REINIT // Not tested if needed!

// C3 fix: TFT_SDA_READ must be DISABLED, otherwise TFT_eSPI.h forces TFT_MISO to -1
// which blocks the SPI port on ESP32-C3 with Arduino Core >= 2.0.15
// See: https://github.com/Bodmer/TFT_eSPI/issues/3384 and #3743
// TFT_MISO must be set to a valid unused GPIO (not -1, not same as MOSI!)
// #define TFT_SDA_READ
#define TFT_MISO (5) // Dummy MISO pin (unused GPIO) - required for C3 SPI to work

#define TFT_MOSI (8) // SPI Data
#define TFT_SCLK (7) // SPI Clock
#define TFT_CS (-1)  // Chip Select -> over IO Expander! -> extra class defined!
#define TFT_DC (10)  // SPI Data Command, aka Register Select or RS
#define TFT_RST (-1) // SPI Reset -> over IO Expander! -> extra class defined!

// Fonts to load for TFT.
// #define LOAD_GLCD  // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~353
#define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
// #define LOAD_FONT6  // Font 6. Large 48 pixel font, needs ~2666 bytes in FLASH, only characters 1234567890:-.apm
// #define LOAD_FONT7  // Font 7. 7-segment 48 pixel font, needs ~2438 bytes in FLASH, only characters 1234567890:.
// #define LOAD_FONT8  // Font 8. Large 75 pixel font needs ~3256 bytes in FLASH, only characters 1234567890:-.
// #define LOAD_FONT8N // Font 8. Alternative to Font 8 above, slightly narrower, so 3 digits fit a 160 pixel TFT
// #define LOAD_GFXFF  // FreeFonts. Include access to the 48 Adafruit_GFX free fonts FF1 to FF48 and custom fonts
#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason....

// 40MHz: runs stable on the MarvelTubes Mini (ESP32-C3); 10MHz was only the value from the first bring-up
#define SPI_FREQUENCY 40000000

// Force the TFT_eSPI library to not over-write all this
#define USER_SETUP_LOADED

#endif // #ifdef HARDWARE_MARVELTUBESMINI_CLOCK

/**************************
 *    D-Esign Clock       *
 **************************/
#ifdef HARDWARE_DESIGN_CLOCK
#define DEVICE_NAME "D-Esign"
#define DEVICE_MANUFACTURER "D-Esign"
#define DEVICE_MODEL "D-Esign IPS Tube Clock"
#define DEVICE_HW_VERSION "1.0"

// WS2812B LED chain: GPIO19 -> R5 -> Gate of Q5, Source=GND, Drain -> R25 -> DIN LED1 -> ... -> LED6
#define BACKLIGHTS_PIN (19)
#define NUM_BACKLIGHT_LEDS (6)

// Touch rings: metal rings connected to ESP32 capacitive touch inputs (TOUCH8/TOUCH9).
// touchRead() returns a raw capacitance value; lower = touched, higher = idle.
// CAPACITIVE_TOUCH_BUTTONS switches Button::isButtonDown() from digitalRead to touchRead.
#define CAPACITIVE_TOUCH_BUTTONS // Use touchRead() instead of digitalRead() for buttons
#define TOUCH_THRESHOLD (25)     // touchRead() below this = touched (idle RIGHT≈38, LEFT≈51, touched≈4-8)
#define BUTTON_LEFT_PIN (32)     // GPIO32 = TOUCH9 = left  metal ring
#define BUTTON_MODE_PIN (-1)     // No mode button
#define BUTTON_RIGHT_PIN (33)    // GPIO33 = TOUCH8 = right metal ring
#define BUTTON_POWER_PIN (-1)    // No power button

// I2C to DS3231 RTC
#define RTC_SCL_PIN (22)
#define RTC_SDA_PIN (23)

// Buzzer pin (identified by GPIO scan: GPIO21 causes speaker/buzzer to sound).
#define BUZZER_PIN (21)

// Chip Select lines are directly connected GPIOs (no shift register, no I2C expander).
// Order: Seconds Ones, Seconds Tens, Minutes Ones, Minutes Tens, Hours Ones, Hours Tens
// GPIO 25 = Seconds Ones (rightmost)    GPIO 26 = Seconds Tens
// GPIO 12 = Minutes Ones                GPIO 14 = Minutes Tens
// GPIO 18 = Hours Ones                  GPIO 17 = Hours Tens (leftmost)
#define CSSR_DATA_PIN (-1)  // No shift register
#define CSSR_CLOCK_PIN (-1) // No shift register
#define CSSR_LATCH_PIN (-1) // No shift register

// GPIO 15 controls display backlight (LEDA) via Q4 transistor.
#define TFT_ENABLE_PIN (15) // GPIO 15 controls LEDA via Q4 transistor (LOW = ON)

// Configure library \TFT_eSPI\User_Setup.h: ST7735S 80x160 display (panel: NF P096H-09B).
#define ST7735_DRIVER       // ST7735S display controller
#define ST7735_REDTAB160x80 // colstart=24, rowstart=0

#define TFT_WIDTH 80
#define TFT_HEIGHT 160
#define CGRAM_OFFSET // Apply colstart/rowstart offsets

// SPI to displays: 3-wire SPI (MOSI/SDA only, no MISO), no CS pin (manually controlled via GPIOs for each display).
#define TFT_SDA_READ
#define TFT_MOSI (13) // SPI MOSI
#define TFT_SCLK (2)  // SPI Clock
#define TFT_CS (-1)   // Chip Select: manually controlled via GPIO for each display (no library CS)
#define TFT_DC (16)   // SPI Data/Command
#define TFT_RST (4)   // Reset

// Color order: ST7735S on this panel uses BGR internally.
// CONFIRMED by SPI test: sending 0xF800 (RGB red) showed blue -> BGR=1 fix required.
#define TFT_RGB_ORDER TFT_BGR

// Fonts to load for TFT.
// #define LOAD_GLCD  // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~353 bytes in FLASH
// #define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason on some boards....

// 27MHz confirmed working in raw SPI test (ST7735S spec max ~15MHz, but 27MHz stable on ESP32 WROOM-32)
#define SPI_FREQUENCY 27000000

// Force the TFT_eSPI library to not over-write all this
#define USER_SETUP_LOADED

#endif // #ifdef HARDWARE_DESIGN_CLOCK

/**************************
 *   BeFunS HG6 Clock     *
 **************************/
// BeFunS HG6 clock, PCB marking "F-V2024-V6.2": ESP32-D0WD V3, 8MB flash (BoyaMicro 25Q64), 8MB PSRAM
// (GPIO16/17 - not usable), CH340C with auto-reset, XL1307 RTC (DS1307 clone), 3 buttons,
// 6 small 80x160 displays with one WS2812 LED on each display module.
// All pins below were measured on the PCB (continuity tester + GPIO scanner).
// Displays (ST7735 REDTAB 160x80), DC/RST, color order, buttons, RTC and buzzer pins verified on the clock.
#ifdef HARDWARE_BEFUNS_CLOCK
#define DEVICE_NAME "BeFunS-HG6"
#define DEVICE_MANUFACTURER "BeFunS"
#define DEVICE_MODEL "BeFunS HG6 IPS Tube Clock (PCB F-V2024-V6.2)"
#define DEVICE_HW_VERSION "6.2"

// WS2812 LED chain: GPIO12 -> socket K1 A9, K1 A10 -> K2 A9 -> ... (one LED per display module).
// GPIO12 is the MTDI strapping pin (flash voltage); it is held LOW externally at boot.
#define BACKLIGHTS_PIN (12)
#define NUM_BACKLIGHT_LEDS (6)

// Buttons, active LOW, external pull-ups (GPIO35/36 are input-only).
#define BUTTON_LEFT_PIN (36)  // T1, left button
#define BUTTON_MODE_PIN (35)  // T2, middle button
#define BUTTON_RIGHT_PIN (32) // T3, right button
#define BUTTON_POWER_PIN (-1) // No power button

// I2C to XL1307 RTC (DS1307 compatible, address 0x68), handled by the RTClib code path.
// Found with an I2C scan.
#define RTC_SCL_PIN (22)
#define RTC_SDA_PIN (21)

// Buzzer, driven directly by the GPIO (no transistor on the board); confirmed with a tone test.
// Its coil pulls GPIO19 LOW when idle. Not used by the firmware yet; keep beeps short.
#define BUZZER_PIN (19)

// Chip Select lines are directly connected GPIOs (socket pin A4), see ChipSelect.cpp.
#define CSSR_DATA_PIN (-1)  // No shift register
#define CSSR_CLOCK_PIN (-1) // No shift register
#define CSSR_LATCH_PIN (-1) // No shift register

// Display backlight (socket pin A3) is hard-wired (0 V, no GPIO, no transistor on the board).
// No hardware dimming and no display power switch -> software dimming via alpha blending.
#define TFT_ENABLE_PIN (-1)

// Configure library \TFT_eSPI\User_Setup.h: ST7735 80x160 display (verified on the clock).
#define ST7735_DRIVER
#define ST7735_REDTAB160x80 // colstart=24, rowstart=0, no inversion (GREENTAB160x80 showed black as white and a 2/1 pixel offset)
#define TFT_WIDTH 80
#define TFT_HEIGHT 160
#define CGRAM_OFFSET // Apply colstart/rowstart offsets

// SPI to displays: shared bus on socket pins A5..A8, no MISO, CS controlled per display via GPIO.
// TFT_SDA_READ keeps TFT_MISO at -1, so the VSPI default MISO (GPIO19, buzzer) is not claimed.
#define TFT_SDA_READ
#define TFT_MOSI (23) // Socket A8
#define TFT_SCLK (18) // Socket A7
#define TFT_CS (-1)   // Chip Select: manually controlled via GPIO for each display (no library CS)
#define TFT_DC (25)   // Socket A6 (verified)
#define TFT_RST (26)  // Socket A5 (verified)

// Fonts to load for TFT.
#define LOAD_FONT2  // Font 2. Small 16 pixel high font, needs ~353 bytes in FLASH
#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason on some boards....

// Conservative SPI clock (works); higher values not tested yet.
#define SPI_FREQUENCY 20000000

// Force the TFT_eSPI library to not over-write all this
#define USER_SETUP_LOADED

#endif // #ifdef HARDWARE_BEFUNS_CLOCK

/**************************
 *    Rotrics Nextube     *
 **************************/
// Pinout taken from the open source Nextube-Remaster firmware (components/board/include/board_pins.h),
// reverse engineered from the Nextube HW Rev 1.31 (2022/01/19) with ESP32-WROVER-E (16MB flash, 8MB PSRAM).
#ifdef HARDWARE_NEXTUBE_CLOCK
#define DEVICE_NAME "Nextube"
#define DEVICE_MANUFACTURER "Rotrics"
#define DEVICE_MODEL "Rotrics Nextube"
#define DEVICE_HW_VERSION "1.31"

// WS2812 (GRB) LEDs, one under each display.
#define BACKLIGHTS_PIN (32)
#define NUM_BACKLIGHT_LEDS (6)

// Three capacitive touch pads on the top of the case (no mechanical buttons).
// The idle value of the pads depends on the case and the surroundings, so a fixed threshold does not fit.
// TOUCH_THRESHOLD_PERCENT: a pad counts as touched when touchRead() drops below this percentage of the
// idle value measured at start-up (the Nextube-Remaster firmware uses the same 80% rule).
#define CAPACITIVE_TOUCH_BUTTONS     // Use touchRead() instead of digitalRead() for buttons
#define TOUCH_THRESHOLD_PERCENT (80) // touched = touchRead() < 80% of the idle baseline
// Physical pad order on the case: GPIO4 left, GPIO2 middle, GPIO15 right (as in touch_input.c of Nextube-Remaster;
// the comments in its board_pins.h swap left and middle). Mapped to the functions menu, minus, plus from left to right.
#define BUTTON_LEFT_PIN (2)          // GPIO2  = TOUCH2 = middle pad -> minus (decrement), long press: exit menu / toggle displays
#define BUTTON_MODE_PIN (4)          // GPIO4  = TOUCH0 = left pad   -> menu (next menu item)
#define BUTTON_RIGHT_PIN (15)        // GPIO15 = TOUCH3 = right pad  -> plus (increment), long press: next menu item
#define BUTTON_POWER_PIN (-1)        // No power button

// I2C to PCF8563 RTC (address 0x51).
#define RTC_SCL_PIN (22)
#define RTC_SDA_PIN (23)

// Not used by this firmware: audio DAC output to the amplifier on GPIO25 (GPIO26 is shared with LCD2 CS),
// microphone on GPIO35 (ADC1_CH7), optional SHT30 sensor at I2C address 0x44.

// Chip Select lines are directly connected GPIOs (no shift register, no I2C expander), see ChipSelect.cpp.
#define CSSR_DATA_PIN (-1)  // No shift register
#define CSSR_CLOCK_PIN (-1) // No shift register
#define CSSR_LATCH_PIN (-1) // No shift register

// GPIO19 drives the shared backlight (LEDA) of all displays, active LOW, PWM capable -> hardware dimming.
#define TFT_ENABLE_PIN (19)
#define TFT_PWM_CHANNEL 0       // Use PWM channel 0 for TFT dimming
#define DIM_WITH_ENABLE_PIN_PWM // Enable hardware dimming with TFT_ENABLE_PIN
#define DIM_SKIP_SOFTWARE_ALPHA // Hardware handles dimming; skip software alpha blending in image loader

// Configure library \TFT_eSPI\User_Setup.h: ST7735 80x160 display.
// Nextube-Remaster: MADCTL MY|MX|BGR, column offset 24, row offset 0, no inversion.
#define ST7735_DRIVER       // ST7735 display controller
#define ST7735_REDTAB160x80 // colstart=24, rowstart=0, MADCTL MX|MY in rotation 0

#define TFT_WIDTH 80
#define TFT_HEIGHT 160
#define CGRAM_OFFSET // Apply colstart/rowstart offsets

// SPI to displays: MOSI only, no MISO, no library CS (manually controlled via GPIOs for each display).
#define TFT_SDA_READ
#define TFT_MOSI (13) // SPI MOSI
#define TFT_SCLK (12) // SPI Clock
#define TFT_CS (-1)   // Chip Select: manually controlled via GPIO for each display (no library CS)
#define TFT_DC (14)   // SPI Data/Command
#define TFT_RST (27)  // Reset (wired to displays 4-6 only, displays 1-3 have RST tied to 3.3V; the init sequence starts with a software reset)

// Color order: BGR (MADCTL 0xC8 in the Nextube-Remaster init sequence).
#define TFT_RGB_ORDER TFT_BGR

// Fonts to load for TFT.
// #define LOAD_GLCD  // Font 1. Original Adafruit 8 pixel font needs ~1820 bytes in FLASH
#define LOAD_FONT2 // Font 2. Small 16 pixel high font, needs ~353 bytes in FLASH
// #define LOAD_FONT4 // Font 4. Medium 26 pixel high font, needs ~5848 bytes in FLASH, 96 characters
#define SMOOTH_FONT // MUST REMAIN ACTIVE OTHERWISE BUTTON CONFIG IS CORRUPTED for some reason on some boards....

// Nextube-Remaster runs the displays at 26 MHz (APB/3 = 26.67 MHz).
#define SPI_FREQUENCY 27000000

// Definitions for PWM frequency and resolution for TFT dimming.
#define TFT_PWM_FREQ 20000   // PWM frequency for TFT dimming (Hz)
#define TFT_PWM_RESOLUTION 8 // PWM resolution for TFT dimming (bits)

// Force the TFT_eSPI library to not over-write all this
#define USER_SETUP_LOADED

#endif // #ifdef HARDWARE_NEXTUBE_CLOCK

#endif /* GLOBAL_DEFINES_H_ */
