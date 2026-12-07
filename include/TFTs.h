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

  // Incremental image loading into the shared image buffer (used by the countdown).
  bool BeginImageLoad(uint8_t file_index);
  bool ContinueImageLoad(uint32_t budget_ms); // true when the image is fully in the buffer
  void CancelImageLoad();
  bool IsImageInBuffer(uint8_t file_index) { return FileInBuffer == file_index; }
  void PushBufferRows(uint16_t first_row, uint16_t rows);

  String clockFaceToName(uint8_t clockFace);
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

#ifndef USE_CLK_FILES
  // State of an incremental BMP load.
  fs::File loadFile;
  uint32_t loadPalette[256];
  uint32_t loadLineSize = 0;
  uint16_t loadBitDepth = 0;
  int16_t loadW = 0, loadX = 0, loadY = 0, loadRow = -1;
  uint8_t loadFileIndex = 255;
#endif

  String patterns_str[9] = {"1", "2", "3", "4", "5", "6", "7", "8", "9"};
  void loadClockFacesNames();
};

extern TFTs tfts;

#endif // TFTS_H
