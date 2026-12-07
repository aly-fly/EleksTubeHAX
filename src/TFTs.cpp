#include "MQTT_client_ips.h"
#include "TFTs.h"
#include "SetupPortal.h"
#include "WiFi_WPS.h"

void TFTs::begin()
{
  chip_select.begin();
  chip_select.setAll(); // Start with all displays selected for broadcast init
  delay(5);             // settling time (needed for I2C expander, harmless for others)

#ifdef DIM_WITH_ENABLE_PIN_PWM
  // If hardware dimming is used, init ledc, set the pin and channel for PWM and set frequency and resolution
  ledcSetup(TFT_PWM_CHANNEL, TFT_PWM_FREQ, TFT_PWM_RESOLUTION); // PWM, globally defined
  ledcWrite(TFT_PWM_CHANNEL, CALCDIMVALUE(0));                  // Set initial dimming value to 0 (off)
#elif defined(TFT_ENABLE_PIN) && TFT_ENABLE_PIN >= 0
  pinMode(TFT_ENABLE_PIN, OUTPUT); // Set pin for turning display power on and off.
#endif
  InvalidateImageInBuffer(); // Signal, that the image in the buffer is invalid and needs to be reloaded and refilled
  init(); // Initialize the super class.
#ifdef CS_DIRECT_GPIO
  // After TFT_eSPI::init(), the VSPI hardware may have reconfigured one of the CS GPIO pins
  // as a default SPI signal (e.g. GPIO5 as VSPI SS, GPIO19 as VSPI MISO), leaving it as an
  // input or in an unexpected state which holds the CS line active for that display.
  // reclaimPins() uses gpio_reset_pin() to release all CS pins back to software GPIO control.
  chip_select.reclaimPins(); // regain control of per-digit CS pins after TFT_eSPI::init()
  chip_select.setAll();      // After regain control, start with all displays selected again
#endif
  fillScreen(TFT_BLACK); // to avoid/reduce flickering patterns on the screens

#ifdef DIM_WITH_ENABLE_PIN_PWM
  delay(100);                                                             // give some time to avoid glitches on power up
  ledcAttachPin(TFT_ENABLE_PIN, TFT_PWM_CHANNEL);                         // Attach the pin to the PWM channel -> this "enables" (backlight power on) the displays
  ledcChangeFrequency(TFT_PWM_CHANNEL, TFT_PWM_FREQ, TFT_PWM_RESOLUTION); // need to set the frequency and resolution again to have the hardware dimming working properly
#endif
  enableAllDisplays(); // Signal, that the displays are enabled now and do the hardware dimming, if available and enabled

  if (!LittleFS.begin(false, "/littlefs", 5, "littlefs")) // Initialize LittleFS (partition label: littlefs)
  {
    Serial.println("LittleFS initialization failed!");
    NumberOfClockFaces = 0;
    return;
  }

  NumberOfClockFaces = CountNumberOfClockFaces();
  loadClockFacesNames();
}

void TFTs::reinit()
{
  if (!TFTsEnabled) // perform re-init only if displays are actually off. HA sends ON command together with clock face change which causes flickering.
  {
#ifndef TFT_SKIP_REINIT
    // Start with all displays selected.
    chip_select.begin();
    chip_select.setAll(); // Start again with all displays selected.

#ifdef DIM_WITH_ENABLE_PIN_PWM
    ledcAttachPin(TFT_ENABLE_PIN, TFT_PWM_CHANNEL);
    ledcChangeFrequency(TFT_PWM_CHANNEL, TFT_PWM_FREQ, TFT_PWM_RESOLUTION);
#elif defined(TFT_ENABLE_PIN) && TFT_ENABLE_PIN >= 0
    pinMode(TFT_ENABLE_PIN, OUTPUT); // Set pin for turning display power on and off.
#endif
    InvalidateImageInBuffer(); // Signal, that the image in the buffer is invalid and needs to be reloaded and refilled
    init();                    // Initialize the super class (again).
#if defined(HARDWARE_MARVELTUBES_CLOCK)
    chip_select.reclaimPins(); // regain control of per-digit CS pins after TFT_eSPI::init()
    chip_select.setAll();      // After regain control, start with all displays selected again
#endif
    fillScreen(TFT_BLACK); // to avoid/reduce flickering patterns on the screens
    enableAllDisplays();   // Signal, that the displays are enabled now
#else                      // TFT_SKIP_REINIT
    enableAllDisplays(); // skip full inintialization, just reenable displays by signaling to enable them
#endif                     // TFT_SKIP_REINIT
  }
}

void TFTs::clear()
{
  // Start with all displays selected.
  chip_select.setAll();
  enableAllDisplays();
}

void TFTs::loadClockFacesNames()
{
  int8_t i = 0;
  const char *filename = "/clockfaces.txt";
  Serial.println("Loading clock face names...");
  fs::File f = LittleFS.open(filename);
  if (!f)
  {
    Serial.println("ERROR: LittleFS clockfaces.txt not found.");
    return;
  }
  while (f.available() && i < 9)
  {
    patterns_str[i] = f.readStringUntil('\n');
    patterns_str[i].replace("\r", "");
    Serial.println(patterns_str[i]);
    i++;
  }
  f.close();
}

void TFTs::showNoWifiStatus()
{
  chip_select.setSecondsOnes();
  setTextColor(TFT_RED, TFT_BLACK);
#ifdef HARDWARE_MARVELTUBESMINI_CLOCK
  fillRect(0, TFT_HEIGHT - 14, TFT_WIDTH, 14, TFT_BLACK);
  setCursor(5, TFT_HEIGHT - 14, 2);
#else
  fillRect(0, TFT_HEIGHT - 27, TFT_WIDTH, 27, TFT_BLACK);
  setCursor(5, TFT_HEIGHT - 27, 4); // Font 4. 26 pixel high
#endif
  print("NO WiFi!");
}

void TFTs::showNoMqttStatus()
{
  chip_select.setSecondsTens();
  setTextColor(TFT_RED, TFT_BLACK);
#ifdef HARDWARE_MARVELTUBESMINI_CLOCK
  fillRect(0, TFT_HEIGHT - 14, TFT_WIDTH, 14, TFT_BLACK);
  setCursor(5, TFT_HEIGHT - 14, 2);
#else
  fillRect(0, TFT_HEIGHT - 27, TFT_WIDTH, 27, TFT_BLACK);
  setCursor(5, TFT_HEIGHT - 27, 4);
#endif
  print("NO MQTT!");
}

void TFTs::enableAllDisplays()
{
  TFTsEnabled = true;
#ifdef HARDWARE_MARVELTUBESMINI_CLOCK
  chip_select.setDim(CALCDIMVALUE(dimming)); // Reg 0x02: backlight on (VCC was never cut)
#else
  chip_select.setEnabled(true);
#ifdef DIM_WITH_ENABLE_PIN_PWM
  // if hardware dimming is used, only activate with the current dimming value
  ProcessUpdatedDimming();
#endif
#endif
}

void TFTs::disableAllDisplays()
{
  TFTsEnabled = false;
#ifdef HARDWARE_MARVELTUBESMINI_CLOCK
  chip_select.setDim(CALCDIMVALUE(0)); // Reg 0x02 = 0: backlight off, VCC stays on
#else
  chip_select.setEnabled(false);
#ifdef DIM_WITH_ENABLE_PIN_PWM
  // if hardware dimming is used, deactivate via the dimming value
  ProcessUpdatedDimming();
#endif
#endif
}

void TFTs::toggleAllDisplays()
{
  if (TFTsEnabled)
  {
    disableAllDisplays();
  }
  else
  {
    enableAllDisplays();
  }
}

void TFTs::setDigit(uint8_t digit, uint8_t value, show_t show)
{
  if (TFTsEnabled)
  { // only do this, if the displays are enabled
    uint8_t old_value = digits[digit];
    digits[digit] = value;

    if (show != no && (old_value != value || show == force))
    {
      showDigit(digit);

      if (digit == SECONDS_ONES)
        if (WifiState != connected)
        {
          showNoWifiStatus();
        }

#if defined(MQTT_PLAIN_ENABLED) || defined(MQTT_HOME_ASSISTANT)
      if (digit == SECONDS_TENS)
        if (!MQTTConnected
#ifdef WEB_SETUP_PORTAL
            && hax.mqtt_host[0] != '\0' // no broker configured -> not an error
#endif
        )
        {
          showNoMqttStatus();
        }
#endif
    }
  }
}

/*
 * Displays the bitmap for the value to the given digit.
 */

void TFTs::showDigit(uint8_t digit)
{
  if (TFTsEnabled)
  { // only do this, if the displays are enabled
    chip_select.setDigit(digit);

    if (digits[digit] == blanked)
    { // Blank Zero
      fillScreen(TFT_BLACK);
    }
    else
    {
      uint8_t file_index = current_graphic * 10 + digits[digit];
      DrawImage(file_index);

      uint8_t NextNumber = digits[SECONDS_ONES] + 1;
      if (NextNumber > 9)
        NextNumber = 0; // pre-load only seconds, because they are drawn first
      NextFileRequired = current_graphic * 10 + NextNumber;
    }
#ifdef CS_DIRECT_GPIO
    chip_select.update();
#endif
  }
  // else { } //display is disabled, do nothing
}

void TFTs::LoadNextImage()
{
  if (NextFileRequired != FileInBuffer)
  {
#ifdef DEBUG_OUTPUT_IMAGES
    Serial.println("Preload next img");
#endif
    LoadImageIntoBuffer(NextFileRequired);
  }
}

void TFTs::InvalidateImageInBuffer()
{                     // force reload from Flash with new dimming settings
  FileInBuffer = 255; // invalid, always load first image
}

void TFTs::ProcessUpdatedDimming()
{
#if defined(HARDWARE_MARVELTUBESMINI_CLOCK)
  // Dimming via Reg 0x02 (PWM backlight). Reg 0x01 (VCC) is never touched during normal on/off.
  chip_select.setDim(TFTsEnabled ? CALCDIMVALUE(dimming) : CALCDIMVALUE(0));
#elif defined(DIM_WITH_ENABLE_PIN_PWM)
  // hardware dimming is done via PWM on the pin defined by TFT_ENABLE_PIN
  // ONLY for IPSTUBE clocks in the moment! Other clocks may be damaged!
  if (TFTsEnabled)
  {
    ledcWrite(TFT_PWM_CHANNEL, CALCDIMVALUE(dimming));
  }
  else
  {
    // no dimming means 255 (full brightness)
    ledcWrite(TFT_PWM_CHANNEL, CALCDIMVALUE(0));
  }
#else
  // "software" dimming is done via alpha blending in the image drawing function
  // signal that the image in the buffer is invalid and needs to be reloaded and refilled
  InvalidateImageInBuffer();
#endif
}

bool TFTs::FileExists(const char *path)
{
  fs::File f = LittleFS.open(path, "r");
  bool Exists = ((f == true) && !f.isDirectory());
  f.close();
  return Exists;
}

// These BMP functions are stolen directly from the TFT_SPIFFS_BMP example in the TFT_eSPI library.
// Unfortunately, they aren't part of the library itself, so I had to copy them.
// I've modified DrawImage to buffer the whole image at once instead of doing it line-by-line.

// Too big to fit on the stack.
uint16_t TFTs::UnpackedImageBuffer[TFT_HEIGHT][TFT_WIDTH];

#ifndef USE_CLK_FILES

int8_t TFTs::CountNumberOfClockFaces()
{
  int8_t i, found;
  char filename[10];

  Serial.print("Searching for BMP clock files... ");
  found = 0;
  for (i = 1; i < 10; i++)
  {
    sprintf(filename, "/%d.bmp", i * 10); // search for files 10.bmp, 20.bmp,...
    if (!FileExists(filename))
    {
      found = i - 1;
      break;
    }
  }
  Serial.print(found);
  Serial.println(" fonts found.");
  return found;
}

bool TFTs::LoadImageIntoBuffer(uint8_t file_index)
{
  uint32_t StartTime = millis();
  if (!BeginImageLoad(file_index))
    return (false);
  while (!ContinueImageLoad(UINT32_MAX))
    ;
#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print("img load time: ");
  Serial.println(millis() - StartTime);
#endif
  return (FileInBuffer == file_index);
}

// Incremental BMP loading: BeginImageLoad() reads the header and palette, ContinueImageLoad() decodes
// rows until its time budget is spent. Lets the countdown animate while a digit image loads.
bool TFTs::BeginImageLoad(uint8_t file_index)
{
  CancelImageLoad();
  FileInBuffer = 255; // the buffer is overwritten from here on

  // Filenames are no bigger than "255.bmp\0"
  char filename[10];
  sprintf(filename, "/%d.bmp", file_index);

#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print("Loading: ");
  Serial.println(filename);
#endif

  // Open requested file on SD card
  loadFile = LittleFS.open(filename, "r");
  if (!loadFile)
  {
    Serial.print("File not found: ");
    Serial.println(filename);
    return (false);
  }

  uint32_t seekOffset, headerSize, paletteSize = 0;
  int16_t w, h;

  // black background - clear whole buffer
  memset(UnpackedImageBuffer, '\0', sizeof(UnpackedImageBuffer));

  uint16_t magic = read16(loadFile);
  if (magic == 0xFFFF)
  {
    Serial.print("Can't openfile. Make sure you upload the LittleFS image with BMPs. : ");
    Serial.println(filename);
    loadFile.close();
    return (false);
  }

  if (magic != 0x4D42)
  {
    Serial.print("File not a BMP. Magic: ");
    Serial.println(magic);
    loadFile.close();
    return (false);
  }

  read32(loadFile);              // filesize in bytes
  read32(loadFile);              // reserved
  seekOffset = read32(loadFile); // start of bitmap
  headerSize = read32(loadFile); // header size
  w = read32(loadFile);          // width
  h = read32(loadFile);          // height
  read16(loadFile);              // color planes (must be 1)
  loadBitDepth = read16(loadFile);

  // center image on the display
  int16_t x = (TFT_WIDTH - w) / 2;
  int16_t y = (TFT_HEIGHT - h) / 2;

#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print(" image W, H, BPP: ");
  Serial.print(w);
  Serial.print(", ");
  Serial.print(h);
  Serial.print(", ");
  Serial.println(loadBitDepth);
  Serial.print(" dimming: ");
  Serial.println(dimming);
  Serial.print(" offset x, y: ");
  Serial.print(x);
  Serial.print(", ");
  Serial.println(y);
#endif
  if (read32(loadFile) != 0 || (loadBitDepth != 24 && loadBitDepth != 1 && loadBitDepth != 4 && loadBitDepth != 8))
  {
    Serial.println("BMP format not recognized.");
    loadFile.close();
    return (false);
  }
  if (w <= 0 || h <= 0 || w > TFT_WIDTH || h > TFT_HEIGHT)
  {
    Serial.println("BMP size not supported.");
    loadFile.close();
    return (false);
  }

  if (loadBitDepth <= 8) // 1,4,8 bit bitmap: read color palette
  {
    read32(loadFile);
    read32(loadFile);
    read32(loadFile); // size, w resolution, h resolution
    paletteSize = read32(loadFile);
    if (paletteSize == 0 || paletteSize > 256)
      paletteSize = pow(2, loadBitDepth); // if 0, size is 2^bitDepth
    loadFile.seek(14 + headerSize);        // start of color palette
    for (uint16_t i = 0; i < paletteSize; i++)
    {
      loadPalette[i] = read32(loadFile);
    }
  }

  loadFile.seek(seekOffset);

  loadW = w;
  loadX = x;
  loadY = y;
  loadRow = h - 1; // row is decremented as the BMP image is drawn bottom up
  loadLineSize = ((loadBitDepth * w + 31) >> 5) * 4;
  loadFileIndex = file_index;
  return (true);
}

bool TFTs::ContinueImageLoad(uint32_t budget_ms)
{
  if (!loadFile)
    return (true); // nothing in progress

  uint32_t StartTime = millis();
  uint8_t lineBuffer[loadLineSize];
  uint16_t r, g, b;

  while (loadRow >= 0)
  {
    loadFile.read(lineBuffer, loadLineSize);
    uint8_t *bptr = lineBuffer;

    // Convert 24 to 16 bit colours while copying to output buffer.
    for (int16_t col = 0; col < loadW; col++)
    {
      if (loadBitDepth == 24)
      {
        b = *bptr++;
        g = *bptr++;
        r = *bptr++;
      }
      else
      {
        uint32_t c = 0;
        if (loadBitDepth == 8)
        {
          c = loadPalette[*bptr++];
        }
        else if (loadBitDepth == 4)
        {
          c = loadPalette[(*bptr >> ((col & 0x01) ? 0 : 4)) & 0x0F];
          if (col & 0x01)
            bptr++;
        }
        else
        { // bitDepth == 1
          c = loadPalette[(*bptr >> (7 - (col & 0x07))) & 0x01];
          if ((col & 0x07) == 0x07)
            bptr++;
        }
        b = c;
        g = c >> 8;
        r = c >> 16;
      }

      uint16_t color = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xFF) >> 3);
#ifndef DIM_SKIP_SOFTWARE_ALPHA // skip alpha blending for dimming if hardware dimming is used
      if (dimming < 255)
      { // only dim when needed
        color = alphaBlend(dimming, color, TFT_BLACK);
      } // dimming
#endif

      UnpackedImageBuffer[loadRow + loadY][col + loadX] = color;
    } // col
    loadRow--;

    if (loadRow >= 0 && (millis() - StartTime) >= budget_ms)
      return (false);
  } // row

  FileInBuffer = loadFileIndex;
  loadFile.close();
  return (true);
}
#endif

#ifdef USE_CLK_FILES

// CLK files load in one go; the incremental API just wraps the blocking loader.
bool TFTs::BeginImageLoad(uint8_t file_index) { return LoadImageIntoBuffer(file_index); }
bool TFTs::ContinueImageLoad(uint32_t budget_ms) { return (true); }

int8_t TFTs::CountNumberOfClockFaces()
{
  int8_t i, found;
  char filename[10];

  Serial.print("Searching for CLK clock files... ");
  found = 0;
  for (i = 1; i < 10; i++)
  {
    sprintf(filename, "/%d.clk", i * 10); // search for files 10.clk, 20.clk,...
    if (!FileExists(filename))
    {
      found = i - 1;
      break;
    }
  }
  Serial.print(found);
  Serial.println(" fonts found.");
  return found;
}

bool TFTs::LoadImageIntoBuffer(uint8_t file_index)
{
  uint32_t StartTime = millis();

  fs::File bmpFS;
  // Filenames are no bigger than "255.clk\0"
  char filename[10];
  sprintf(filename, "/%d.clk", file_index);

#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print("Loading: ");
  Serial.println(filename);
#endif

  // Open requested file on SD card
  bmpFS = LittleFS.open(filename, "r");
  if (!bmpFS)
  {
    Serial.print("File not found: ");
    Serial.println(filename);
    return (false);
  }

  int16_t w, h, row, col;
  uint16_t r, g, b;

  // black background - clear whole buffer
  memset(UnpackedImageBuffer, '\0', sizeof(UnpackedImageBuffer));

  uint16_t magic = read16(bmpFS);
  if (magic == 0xFFFF)
  {
    Serial.print("Can't openfile. Make sure you upload the LittleFS image with images. : ");
    Serial.println(filename);
    bmpFS.close();
    return (false);
  }

  if (magic != 0x4B43)
  { // look for "CK" header
    Serial.print("File not a CLK. Magic: ");
    Serial.println(magic);
    bmpFS.close();
    return (false);
  }

  w = read16(bmpFS);
  h = read16(bmpFS);

  // center image on the display
  int16_t x = (TFT_WIDTH - w) / 2;
  int16_t y = (TFT_HEIGHT - h) / 2;

#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print(" image W, H: ");
  Serial.print(w);
  Serial.print(", ");
  Serial.println(h);
  Serial.print(" dimming: ");
  Serial.println(dimming);
  Serial.print(" offset x, y: ");
  Serial.print(x);
  Serial.print(", ");
  Serial.println(y);
#endif

  uint8_t lineBuffer[w * 2];

  // 0,0 coordinates are top left
  for (row = 0; row < h; row++)
  {
    bmpFS.read(lineBuffer, sizeof(lineBuffer));
    uint8_t PixM, PixL;

    // Colors are already in 16-bit R5, G6, B5 format
    for (col = 0; col < w; col++)
    {
#ifdef DIM_SKIP_SOFTWARE_ALPHA // skip alpha blending for dimming if hardware dimming is used
      UnpackedImageBuffer[row + y][col + x] = (lineBuffer[col * 2 + 1] << 8) | (lineBuffer[col * 2]);
#else
      if (dimming == 255)
      { // not needed, copy directly
        UnpackedImageBuffer[row + y][col + x] = (lineBuffer[col * 2 + 1] << 8) | (lineBuffer[col * 2]);
      }
      else
      {
        // 16 BPP pixel format: R5, G6, B5 ; bin: RRRR RGGG GGGB BBBB
        PixM = lineBuffer[col * 2 + 1];
        PixL = lineBuffer[col * 2];
        // align to 8-bit value (MSB left aligned)
        r = (PixM) & 0xF8;
        g = ((PixM << 5) | (PixL >> 3)) & 0xFC;
        b = (PixL << 3) & 0xF8;
        r *= dimming;
        g *= dimming;
        b *= dimming;
        r = r >> 8;
        g = g >> 8;
        b = b >> 8;
        UnpackedImageBuffer[row + y][col + x] = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
      } // dimming
#endif
    } // col
  } // row
  FileInBuffer = file_index;

  bmpFS.close();
#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print("img load time: ");
  Serial.println(millis() - StartTime);
#endif
  return (true);
}
#endif

void TFTs::DrawImage(uint8_t file_index)
{

  uint32_t StartTime = millis();
#ifdef DEBUG_OUTPUT_IMAGES
  Serial.println("");
  Serial.print("Drawing image: ");
  Serial.println(file_index);
#endif
  // check if file is already loaded into buffer; skip loading if it is. Saves 50 to 150 msec of time.
  if (file_index != FileInBuffer)
  {
#ifdef DEBUG_OUTPUT_IMAGES
    Serial.println("Not preloaded; loading now...");
#endif
    LoadImageIntoBuffer(file_index);
  }

  bool oldSwapBytes = getSwapBytes();
  setSwapBytes(true);
  pushImage(0, 0, TFT_WIDTH, TFT_HEIGHT, reinterpret_cast<uint16_t *>(UnpackedImageBuffer));
  setSwapBytes(oldSwapBytes);

#ifdef DEBUG_OUTPUT_IMAGES
  Serial.print("img transfer time: ");
  Serial.println(millis() - StartTime);
#endif
}

void TFTs::CancelImageLoad()
{
#ifndef USE_CLK_FILES
  if (loadFile)
  {
    loadFile.close();
    FileInBuffer = 255; // buffer only partially decoded
  }
#endif
}

// Push rows [first_row, first_row + rows) of the image buffer to the currently selected display(s).
void TFTs::PushBufferRows(uint16_t first_row, uint16_t rows)
{
  if (first_row >= TFT_HEIGHT)
    return;
  if (first_row + rows > TFT_HEIGHT)
    rows = TFT_HEIGHT - first_row;
  bool oldSwapBytes = getSwapBytes();
  setSwapBytes(true);
  pushImage(0, first_row, TFT_WIDTH, rows, &UnpackedImageBuffer[first_row][0]);
  setSwapBytes(oldSwapBytes);
}

// These read 16- and 32-bit types from the SD card file.
// BMP data is stored little-endian, Arduino is little-endian too.
// May need to reverse subscript order if porting elsewhere.

uint16_t TFTs::read16(fs::File &f)
{
  uint16_t result;
  reinterpret_cast<uint8_t *>(&result)[0] = f.read(); // LSB
  reinterpret_cast<uint8_t *>(&result)[1] = f.read(); // MSB
  return result;
}

uint32_t TFTs::read32(fs::File &f)
{
  uint32_t result;
  reinterpret_cast<uint8_t *>(&result)[0] = f.read(); // LSB
  reinterpret_cast<uint8_t *>(&result)[1] = f.read();
  reinterpret_cast<uint8_t *>(&result)[2] = f.read();
  reinterpret_cast<uint8_t *>(&result)[3] = f.read(); // MSB
  return result;
}

String TFTs::clockFaceToName(uint8_t clockFace)
{
  return patterns_str[clockFace - 1];
}

uint8_t TFTs::nameToClockFace(String name)
{
  for (int i = 0; i < 9; i++)
  {
    if (patterns_str[i] == name)
    {
      return i + 1;
    }
  }
  return 1;
}
//// END STOLEN CODE
