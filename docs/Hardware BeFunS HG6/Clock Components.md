# BeFunS HG6 IPS Tube Clock

Small "Nixie tube" style clock with six 0.96" IPS displays in glass tubes.

* Box print: "NIXIE TUBE CLOCK - More Than a Clock"
* PCB marking: **F-V2024-V6.2**
* Original firmware: web UI title "Smart Weather clock", version V1.0.8 / V1.0.9. The update function only accepts files with "HG6" in the file name.
* PlatformIO environment: `BeFunS` (`HARDWARE_BEFUNS_CLOCK`)

All pins below were measured on the PCB (continuity tester and a GPIO scanner firmware) and verified with this firmware.

## Identified Components

* **MCU**: **ESP32-D0WD V3** (QFN48, chip revision v3.1), 40 MHz crystal
  * Flash: 8 MB **BoyaMicro 25Q64** (SPI mode DIO, 40 MHz)
  * PSRAM: 8 MB **ESP-PSRAM64H**, uses GPIO16 (CS) and GPIO17 (CLK). Not used by this firmware.
  * WiFi 802.11 b/g/n + Bluetooth

* **USB**: USB-C with a **CH340C** USB-UART bridge and the usual two-transistor auto-reset circuit (DTR/RTS to EN/GPIO0). Flashing works without pressing any button.

* **RTC**: **XINLUDA XL1307** (DS1307 compatible, I2C address `0x68`) with a 32.768 kHz crystal and a **CR1220** backup battery
  * SDA: GPIO21
  * SCL: GPIO22
  * On a new clock the oscillator may be stopped (CH bit set, time 2000-01-01). It starts with the first time sync from NTP.

* **TFT displays**: 6× **ST7735** based 80×160 pixel IPS displays on small plug-in modules
  * TFT_eSPI setting `ST7735_REDTAB160x80` (column offset 24, row offset 0, no color inversion, RGB order)
  * `ST7735_GREENTAB160x80` does **not** fit: inverted colors (black is shown white) and a 2/1 pixel offset
  * SPI frequency: 20 MHz (higher values not tested)
  * Backlight is hard-wired: no transistor, no GPIO, so no hardware dimming. The firmware dims in software.

* **WS2812 RGB LEDs**: 6 in total, one on each display module, daisy-chained through the sockets
  * Data: GPIO12 → socket K1 A9, K1 A10 → K2 A9 → … → K6

* **Buttons**: 3 tact switches, active LOW, external pull-up resistors
  * Left (T1): GPIO36
  * Middle / Mode (T2): GPIO35
  * Right (T3): GPIO32
  * No Power button

* **Buzzer**: GPIO19, driven directly by the GPIO (no transistor). Its coil pulls GPIO19 LOW when idle. Not used by this firmware.

* **Power**: 5 V from USB-C, buck converter (2R2 inductor) for 3.3 V

* There are no other transistors on the board than the two of the auto-reset circuit.

## GPIO Assignment

| GPIO | ESP32 pin | Function |
| --- | --- | --- |
| 0 | 23 | BOOT / auto-reset |
| 1 | 41 | UART TX → CH340C RXD |
| 3 | 40 | UART RX ← CH340C TXD |
| 5 | 34 | CS display K3 (minutes tens) |
| 6 - 11 | | SPI flash |
| 12 | 18 | WS2812 data (strapping pin MTDI, held LOW at boot) |
| 13 | 20 | CS display K1 (hours tens, leftmost) |
| 14 | 17 | CS display K4 (minutes ones) |
| 15 | 21 | CS display K2 (hours ones) |
| 16, 17 | 25, 27 | PSRAM CS / CLK |
| 18 | 35 | TFT SPI SCLK |
| 19 | 38 | Buzzer |
| 21 | 42 | RTC SDA |
| 22 | 39 | RTC SCL |
| 23 | 36 | TFT SPI MOSI |
| 25 | 14 | TFT DC |
| 26 | 15 | TFT RST (shared by all displays) |
| 27 | 16 | CS display K5 (seconds tens) |
| 32 | 12 | Button right (T3) |
| 33 | 13 | CS display K6 (seconds ones, rightmost) |
| 35 | 11 | Button middle / Mode (T2) |
| 36 | 5 | Button left (T1) |
| 2, 4 | 22, 24 | not used / not found |
| 34, 37, 38, 39 | | not connected |

Display sockets K1 to K6 are counted from left to right, with the USB-C connector at the top of the PCB (see "08 - BeFunS HG6 - PCB top.jpg").

## Display socket pinout

Each socket has 2×10 pins. Pins Ax and Bx are connected (every signal is on two pins).

| Pin | Function |
| --- | --- |
| A1 | GND |
| A2 | 3.3 V |
| A3 | Backlight (0 V, hard-wired, not switchable) |
| A4 | CS (one GPIO per socket, see table above) |
| A5 | TFT RST (GPIO26) |
| A6 | TFT DC (GPIO25) |
| A7 | SPI SCLK (GPIO18) |
| A8 | SPI MOSI (GPIO23) |
| A9 | WS2812 data in (K1: GPIO12, K2..K6: A10 of the socket before) |
| A10 | WS2812 data out (to A9 of the next socket) |

## SPI Bus (to TFT displays)

* MOSI: GPIO23
* SCLK: GPIO18
* DC: GPIO25
* RST: GPIO26 (shared for all displays)
* CS: one GPIO per display, controlled by the firmware (no library CS)
* MISO: not connected (`TFT_SDA_READ`, so the VSPI default MISO GPIO19 is not claimed)

## Notes

* GPIO5 (CS of K3) is the default VSPI SS pin. The firmware takes the CS pins back after every display init (`reclaimPins()`).
* GPIO12 is the MTDI strapping pin. If it is HIGH at boot, the ESP32 selects 1.8 V flash voltage and cannot read the 3.3 V flash ("Flash voltage set by a strapping pin to 1.8V", flash ID `ff`). Be careful when probing the ESP32 pins: a solder bridge between pin 18 (GPIO12) and pin 19 (3.3 V) stops the clock from booting.
* Make a full backup of the 8 MB flash before flashing this firmware.

## Pictures

| File | Content |
| --- | --- |
| 01 - 03 | Box |
| 04 - 05 | Box content: display modules, glass tubes, manual, USB cable, base |
| 06 - 07 | Disassembled clock and housing parts |
| 08 | PCB top (USB-C at the top) |
| 09 | PCB bottom |
| 10 | Clock front, running, backlight LEDs on |
| 11 | Clock top: tubes, buttons, USB-C cable |
| 12 | Clock back with the backlight LEDs on |
