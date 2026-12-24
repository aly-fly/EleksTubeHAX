# Rotrics Nextube Clock

Model: **NXT10B**, power supply 5 V / 1 A (label on the bottom plate)

PCB marking: **NEXTUBE V1.31, 2022/01/19**

The part names were read from the chip markings where possible. The GPIO assignment comes from the open source [Nextube-Remaster](https://github.com/MrToast99/Nextube-Remaster) firmware. Displays, LEDs, touch pads and RTC are confirmed working with this firmware; the audio, microphone and sensor pins are not used and were not tested here.

## Identified Components

- **MCU** ESP32 as **ESP32-WROVER-E** module, 240 MHz, see [datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-wrover-e_esp32-wrover-ie_datasheet_en.pdf)
  - Flash: 16 MB embedded in module
  - RAM: 520 KB SRAM + 8 MB PSRAM (PSRAM not used by this firmware)
  - WiFi 802.11 b/g/n + Bluetooth 4.2

- **USB Interface** — USB-C connector with **CH340G** USB-UART bridge (12 MHz crystal X1)
  - Q1/Q2 next to it are most likely the usual auto-reset/download-mode circuit

- **RTC** — **PCF8563** real-time clock (U23, NXP) with crystal Y1, connected via I2C (address `0x51`):
  - SCL: GPIO 22
  - SDA: GPIO 23
  - Backup battery: CR1220 coin cell in holder P2

- **TFT Display boards** — 6× identical plug-in boards with a 7-contact edge connector (4 + 3), each containing:
  - **ST7735** based 80×160 pixel IPS TFT display (panel: NFP096H-09B), 16-bit color, BGR color order
  - 1× RGB LED on the back of the board, at the top

- **WS2812B** RGB LEDs — one per display board, 6 total, chained on GPIO 32

- **Touch Buttons** — 3× capacitive touch pads (brass-colored pins in the top of the housing), connected to ESP32 capacitive touch inputs:
  - Left pad: GPIO 4 (TOUCH0)
  - Middle pad: GPIO 2 (TOUCH2)
  - Right pad: GPIO 15 (TOUCH3)

- **Speaker** — wired to P1, driven by an **LTK8002D** audio amplifier (U3), DAC output on GPIO 25 (not used)

- **Microphone** — small round metal capsule (U13) with an op-amp preamplifier (U14, LMV321), ADC input on GPIO 35 (not used)

- **Temperature/Humidity sensor** — **SHT30** (U25) on the I2C bus, address `0x44` (not used)

- **U4** — unpopulated 16-pin footprint, purpose unknown

## GPIO Assignment

| GPIO | Function |
|------|----------|
| 0    | CS — Minutes Ones (3rd from right) |
| 2    | Touch pad MIDDLE (TOUCH2) |
| 4    | Touch pad LEFT (TOUCH0) |
| 5    | CS — Seconds Tens (2nd from right) |
| 12   | SPI SCLK (TFT clock) |
| 13   | SPI MOSI / SDA |
| 14   | SPI DC / RS (Data/Command) |
| 15   | Touch pad RIGHT (TOUCH3) |
| 18   | CS — Seconds Ones (rightmost) |
| 19   | TFT backlight, shared (LOW = ON, PWM capable) |
| 21   | CS — Minutes Tens (3rd from left) |
| 22   | I2C SCL (RTC, SHT30) |
| 23   | I2C SDA (RTC, SHT30) |
| 25   | Audio DAC output to amplifier |
| 26   | CS — Hours Ones (2nd from left) |
| 27   | TFT RST (displays 4-6 only) |
| 32   | WS2812B LED data |
| 33   | CS — Hours Tens (leftmost) |
| 35   | Microphone (ADC, input-only) |

## SPI Bus (to TFT displays)

- MOSI: GPIO 13
- SCLK: GPIO 12
- DC/RS: GPIO 14
- RST: GPIO 27, wired to displays 4-6 only; the reset of displays 1-3 (counted from the left) is tied to 3.3 V
- CS: per-display GPIO (see table above), active low, manually controlled
- MISO: not connected
- SPI frequency: 27 MHz

## Notes

- No shift register (74HC595) and no I2C IO expander — chip selects are direct GPIOs
- No mechanical buttons — only the three touch pads
- GPIO 0 and GPIO 2 are boot-strapping pins: do not touch the middle pad while entering the download mode
- To open the clock, remove the four screws in the metal bottom plate
