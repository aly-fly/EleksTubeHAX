#ifndef TFTS_H
#define TFTS_H

#define FS_NO_GLOBALS
#include <FS.h>
#include <LittleFS.h>
#include "GLOBAL_DEFINES.h"
#include <TFT_eSPI.h>
#include "ChipSelect.h"

class TFTs : public TFT_eSPI
{
public:
  TFTs() : TFT_eSPI(), chip_select(), TFTsEnabled(false)
  {
#ifndef HARDWARE_IPSTUBE_CLOCK
    for (uint8_t digit = 0; digit < NUM_DIGITS; digit++)
      digits[digit] = 0;
#endif
  }

  // no == Do not send to TFT. yes == Send to TFT if changed. force == Send to TFT.
  enum show_t
  {
    no,
    yes,
    force
  };
  // A digit of 0xFF means blank the screen.
  const static uint8_t blanked = 255;
  // Special "digits" for the clock + values layout (HH MM, seconds on display 5, two values on display 6).
  const static uint8_t values_glyph = 201;       // two values, drawn with scaled-down digits of the current clock face
  const static uint8_t seconds_glyph_base = 100; // 100..159: seconds, tens in the top half and ones in the bottom half

  uint8_t dimming = 255; // amount of dimming graphics
  uint8_t current_graphic = 1;

  void begin();
  void reinit();
  void clear();
  void showNoWifiStatus();
  void showNoMqttStatus();

  void setDigit(uint8_t digit, uint8_t value, show_t show = yes);
  uint8_t getDigit(uint8_t digit) { return digits[digit]; }

  void showAllDigits()
  {
    for (uint8_t digit = 0; digit < NUM_DIGITS; digit++)
      showDigit(digit);
  }
  void showDigit(uint8_t digit);

  // Controls the power to all displays
  void enableAllDisplays();
  void disableAllDisplays();
  void toggleAllDisplays();
  bool isEnabled() { return TFTsEnabled; }

  // Unified display controller (type selected at compile time via #ifdef inside ChipSelect).
  ChipSelect chip_select;

  uint8_t NumberOfClockFaces = 0;
  void LoadNextImage();
  void InvalidateImageInBuffer(); // force reload from Flash with new dimming settings
  void ProcessUpdatedDimming();

  String clockFaceToName(uint8_t clockFace);

  // Values received via MQTT (<root>/<device>/values/set), stored in tenths.
  void setDisplayValues(bool topValid, float top, bool bottomValid, float bottom);
  void clearDisplayValues();
  bool valuesLayoutActive();                           // layout switched on (Home Assistant switch "Values layout")
  bool displayValuesStale();                            // no (fresh) values received
  bool displayValuesChanged() { return valsDirty || displayValuesStale() != valsDrawnStale; } // display 6 must be redrawn
  uint8_t nameToClockFace(String name);

private:
  uint8_t digits[NUM_DIGITS];
  bool TFTsEnabled = false;

  bool FileExists(const char *path);
  int8_t CountNumberOfClockFaces();
  bool LoadImageIntoBuffer(uint8_t file_index);
  void DrawImage(uint8_t file_index);
  uint16_t read16(fs::File &f);
  uint32_t read32(fs::File &f);

  static uint16_t UnpackedImageBuffer[TFT_HEIGHT][TFT_WIDTH];
  uint8_t FileInBuffer = 255; // invalid, always load first image
  uint8_t NextFileRequired = 0;

  // Clock + values layout
  uint16_t (*ComposeBuffer)[TFT_WIDTH] = nullptr; // allocated on first use (too big for static DRAM on the 135x240 clocks)
  bool ensureComposeBuffer();
  bool valsReceived = false;
  bool valsDirty = false;
  bool valsDrawnStale = true;
  uint32_t valsLastUpdate = 0;
  bool valTopValid = false;
  bool valBottomValid = false;
  int16_t valTopTenths = 0;
  int16_t valBottomTenths = 0;
  uint8_t styleFace = 0;          // clock face the style below was taken from (0 = none yet)
  uint16_t accentColor = 0xFC00;  // RGB565
  int16_t glyphX0 = 0, glyphY0 = 0, glyphX1 = TFT_WIDTH - 1, glyphY1 = TFT_HEIGHT - 1; // bounding box of a digit
  void analyzeClockFace();
  void drawValues();
  void drawSeconds(uint8_t seconds);
  void buildSecondsCache();
  uint16_t *secCache = nullptr; // 10 pre-scaled digits for the seconds display
  uint8_t secCacheFace = 0;
  int16_t secW = 0, secH = 0;
  void scaleBufferInto(uint16_t *dst, int16_t stride, int16_t dw, int16_t dh);
  void composeValue(int16_t areaY, int16_t areaH, bool valid, int16_t tenths);
  void composeGlyph(uint8_t value, int16_t dx, int16_t dy, int16_t dw, int16_t dh);
  void composeShape(float ax, float ay, float bx, float by, float r);
  void pushComposeBuffer();

  String patterns_str[9] = {"1", "2", "3", "4", "5", "6", "7", "8", "9"};
  void loadClockFacesNames();
};

extern TFTs tfts;

#endif // TFTS_H
