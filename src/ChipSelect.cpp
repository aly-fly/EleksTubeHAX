#include "ChipSelect.h"
#include <driver/gpio.h>

#ifdef HARDWARE_MARVELTUBESMINI_CLOCK

static bool i2cWriteReg(uint8_t address, uint8_t reg, uint8_t value)
{
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

void ChipSelect::i2cReplayInitSequence(uint8_t address)
{
  static bool replay_done = false;
  if (replay_done)
    return;
  replay_done = true;
  Serial.println("ChipSelect: I2C expander init sequence 01 FE -> 01 FC -> 01 FE");
  i2cWriteReg(address, 0x01, 0xFE);
  delay(90);
  i2cWriteReg(address, 0x01, 0xFC);
  delay(90);
  i2cWriteReg(address, 0x01, 0xFE);
  delay(100);
}

void ChipSelect::begin()
{
  Serial.println("ChipSelect::begin (MarvelTubesMini / I2C expander)");
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(50);

  Wire.beginTransmission(EXPANDER_ADDR);
  bool expander_present = (Wire.endTransmission() == 0);
  Serial.printf("Expander present at 0x%02X: %s\n", EXPANDER_ADDR, expander_present ? "yes" : "no");

  if (expander_present)
  {
    i2cReplayInitSequence(EXPANDER_ADDR);
    setDim(150);
    Serial.println("ChipSelect: I2C expander init done.");
  }
  else
  {
    Serial.println("ChipSelect: I2C expander not found! CHECK WIRING AND DO AN I2C SCAN!");
  }
}

void ChipSelect::clear(bool update_)
{
  i2cWriteReg(EXPANDER_ADDR, EXPANDER_CMD_DIGIT, 0xFF); // all CS high = all deselected
}

void ChipSelect::setAll(bool update_)
{
  i2cWriteReg(EXPANDER_ADDR, EXPANDER_CMD_DIGIT, 0x00); // all CS low = all selected
}

void ChipSelect::setDigit(uint8_t digit, bool update_)
{
  i2cWriteReg(EXPANDER_ADDR, EXPANDER_CMD_DIGIT, cs_masks[digit]);
}

void ChipSelect::setDim(uint32_t duty)
{
  i2cWriteReg(EXPANDER_ADDR, EXPANDER_CMD_DIM, (uint8_t)(duty & 0xFF));
}

void ChipSelect::update() {} // no-op: I2C expander writes are immediate

void ChipSelect::reclaimPins() {} // no-op for MarvelTubesMini

bool ChipSelect::isSecondsOnes() { return true; }
bool ChipSelect::isSecondsTens() { return true; }
bool ChipSelect::isMinutesOnes() { return true; }
bool ChipSelect::isMinutesTens() { return true; }
bool ChipSelect::isHoursOnes() { return true; }
bool ChipSelect::isHoursTens() { return true; }

void ChipSelect::enableAllCSPins() {}
void ChipSelect::disableAllCSPins() {}
void ChipSelect::enableDigitCSPins(uint8_t digit) {}
void ChipSelect::disableDigitCSPins(uint8_t digit) {}

void ChipSelect::setEnabled(bool enabled) {}

#else // !HARDWARE_MARVELTUBESMINI_CLOCK

#ifdef HARDWARE_IPSTUBE_CLOCK
// Define the pins for each LCD's enable wire
// The order is from left to right, so the first pin is for the seconds ones, the last for the hours tens
#ifdef IPSTUBE_GEN3
// ESP32-S3 IPSTube (IPSTubeA_III) direct-GPIO chip selects.
const int lcdEnablePins[NUM_DIGITS] = {GPIO_NUM_3, GPIO_NUM_8, GPIO_NUM_18, GPIO_NUM_17, GPIO_NUM_16, GPIO_NUM_15};
#else
// Classic ESP32 IPSTube:
// LCD2 is the leftmost one         - seconds one - pin 21 as GPIO15
// LCD3 is the second from the left - seconds ten - pin 22 as GPIO2
// LCD4 is the third from the left  - minutes one - pin 23 as GPIO27
// LCD5 is the fourth from the left - minutes ten - pin 17 as GPIO14
// LCD6 is the fifth from the left  - hours one   - pin 18 as GPIO12
// LCD7 is the rightmost one        - hours ten   - pin 20 as GPIO13
const int lcdEnablePins[NUM_DIGITS] = {GPIO_NUM_15, GPIO_NUM_2, GPIO_NUM_27, GPIO_NUM_14, GPIO_NUM_12, GPIO_NUM_13};
#endif // IPSTUBE_GEN3
const int numLCDs = NUM_DIGITS;
#endif

#ifdef HARDWARE_MARVELTUBES_CLOCK
// Define the pins for each LCD's enable wire (left to right: hours tens .. seconds ones)
const int lcdEnablePins[NUM_DIGITS] = {15, 33, 34, 35, 36, 37};
const int numLCDs = NUM_DIGITS;
#endif

#ifdef HARDWARE_MARVELTUBES_GEN2_CLOCK
// Direct CS GPIO lines for MarvelTubes Gen2 (order: seconds ones, seconds tens, minutes ones, minutes tens, hours ones, hours tens)
// GPIO 14 = Seconds Ones (rightmost)    GPIO 27 = Seconds Tens
// GPIO 17 = Minutes Ones                GPIO 5 = Minutes Tens
// GPIO 19 = Hours Ones                  GPIO 22 = Hours Tens (leftmost)
const int lcdEnablePins[NUM_DIGITS] = {GPIO_NUM_14, GPIO_NUM_27, GPIO_NUM_17, GPIO_NUM_5, GPIO_NUM_19, GPIO_NUM_22};
const int numLCDs = NUM_DIGITS;
#endif

#ifdef HARDWARE_DESIGN_CLOCK
// Direct CS GPIO lines (order: seconds ones, seconds tens, minutes ones, minutes tens, hours ones, hours tens)
// GPIO 25 = Seconds Ones (rightmost)    GPIO 26 = Seconds Tens
// GPIO 12 = Minutes Ones                GPIO 14 = Minutes Tens
// GPIO 18 = Hours Ones                  GPIO 17 = Hours Tens (leftmost)
const int lcdEnablePins[NUM_DIGITS] = {GPIO_NUM_25, GPIO_NUM_26, GPIO_NUM_12, GPIO_NUM_14, GPIO_NUM_18, GPIO_NUM_17};
const int numLCDs = NUM_DIGITS;
#endif

#ifdef HARDWARE_BEFUNS_CLOCK
// Direct CS GPIO lines on socket pin A4 (order: seconds ones, seconds tens, minutes ones, minutes tens, hours ones, hours tens)
// K6 GPIO33 = Seconds Ones (rightmost)   K5 GPIO27 = Seconds Tens
// K4 GPIO14 = Minutes Ones               K3 GPIO5  = Minutes Tens
// K2 GPIO15 = Hours Ones                 K1 GPIO13 = Hours Tens (leftmost)
const int lcdEnablePins[NUM_DIGITS] = {GPIO_NUM_33, GPIO_NUM_27, GPIO_NUM_14, GPIO_NUM_5, GPIO_NUM_15, GPIO_NUM_13};
const int numLCDs = NUM_DIGITS;
#endif

#ifdef HARDWARE_NEXTUBE_CLOCK
// Direct CS GPIO lines (order: seconds ones, seconds tens, minutes ones, minutes tens, hours ones, hours tens)
// GPIO 18 = LCD6 = Seconds Ones (rightmost)    GPIO  5 = LCD5 = Seconds Tens
// GPIO  0 = LCD4 = Minutes Ones                GPIO 21 = LCD3 = Minutes Tens
// GPIO 26 = LCD2 = Hours Ones                  GPIO 33 = LCD1 = Hours Tens (leftmost)
const int lcdEnablePins[NUM_DIGITS] = {GPIO_NUM_18, GPIO_NUM_5, GPIO_NUM_0, GPIO_NUM_21, GPIO_NUM_26, GPIO_NUM_33};
const int numLCDs = NUM_DIGITS;
#endif

void ChipSelect::begin()
{
#ifndef CS_DIRECT_GPIO
  pinMode(CSSR_LATCH_PIN, OUTPUT);
  pinMode(CSSR_DATA_PIN, OUTPUT);
  pinMode(CSSR_CLOCK_PIN, OUTPUT);

#ifdef HARDWARE_XUNFENG_CLOCK
  // Xunfeng clock shift register seems to need some pins to be set to LOW or HIGH at the beginning, otherwise it will not work correctly
  // Initialize the shift register pins
  pinMode(GPIO_NUM_14, OUTPUT);
  pinMode(GPIO_NUM_17, OUTPUT);

  digitalWrite(GPIO_NUM_14, LOW);  // Set this pin to LOW
  digitalWrite(GPIO_NUM_17, HIGH); // Set this latch pin to HIGH
#endif // HARDWARE_XUNFENG_CLOCK

  digitalWrite(CSSR_DATA_PIN, LOW);
  digitalWrite(CSSR_CLOCK_PIN, LOW);
  digitalWrite(CSSR_LATCH_PIN, LOW);
  update();
#else  // CS_DIRECT_GPIO
  // Initialize all six different pins for the CS of each LCD as OUTPUT and set it to HIGH (disabled)
  for (int i = 0; i < numLCDs; ++i)
  {
#ifdef DEBUG_OUTPUT_CHIPSELECT
    Serial.print("ChipSelect::begin - Config pin ");
    Serial.print(lcdEnablePins[i]);
    Serial.println(" as OUTPUT, default disabled");
#endif
    gpio_reset_pin(static_cast<gpio_num_t>(lcdEnablePins[i]));
    pinMode(lcdEnablePins[i], OUTPUT);
    digitalWrite(lcdEnablePins[i], DIGIT_CS_INACTIVE_LEVEL);
  }
#endif // CS_DIRECT_GPIO
}

void ChipSelect::clear(bool update_)
{
#ifndef CS_DIRECT_GPIO
  setDigitMap(all_off, update_);
#else
  disableAllCSPins();
#endif
}

void ChipSelect::setAll(bool update_)
{
#ifndef CS_DIRECT_GPIO
  setDigitMap(all_on, update_);
#else
  enableAllCSPins();
#endif
}

void ChipSelect::reclaimPins()
{
#ifdef CS_DIRECT_GPIO
  for (int i = 0; i < numLCDs; ++i)
  {
    gpio_reset_pin(static_cast<gpio_num_t>(lcdEnablePins[i]));
    pinMode(lcdEnablePins[i], OUTPUT);
    digitalWrite(lcdEnablePins[i], DIGIT_CS_INACTIVE_LEVEL); // start with disabled CS
  }
#endif
}

void ChipSelect::setDigit(uint8_t digit, bool update_)
{
#ifndef CS_DIRECT_GPIO
  // Set the bit for the given digit in the digits_map
  setDigitMap(1 << digit, update_);
  if (update_)
    update();
#else
  // Set the actual currentLCD value for the given digit and activate the corresponding LCD

  // first deactivate the current LCD
  disableDigitCSPins(currentLCD);
  // store the current
  currentLCD = digit;
  // activate the new one
  enableDigitCSPins(digit);
  // NO UPDATE, cause update enables and disables the pin, but needs to be "enabled", while eTFT_SPI is writing into it.
#endif
}

void ChipSelect::update()
{
#ifndef CS_DIRECT_GPIO
  // Documented in README.md.  Q7 and Q6 are unused. Q5 is Seconds Ones, Q0 is Hours Tens.
  // Q7 is the first bit written, Q0 is the last.  So we push two dummy bits, then start with
  // Seconds Ones and end with Hours Tens.
  // CS is Active Low, but digits_map is 1 for enable, 0 for disable.  So we bit-wise NOT first.

  uint8_t to_shift = (~digits_map) << 2;

  digitalWrite(CSSR_LATCH_PIN, LOW);
  shiftOut(CSSR_DATA_PIN, CSSR_CLOCK_PIN, LSBFIRST, to_shift);
  digitalWrite(CSSR_LATCH_PIN, HIGH);
#else
  // this is just, to follow the "update" logic of the other hardware!
  // for IPSTUBE clocks, the CS pin is already pulled to LOW by the "setDigit" function and stays there, till another "setDigit" is called.
  // so all writing done by the eTFT_SPI lib functions in the time, the pin is low, will write out directly to the LCD.
  //"Update" never will work, because, if pin was HIGH, no writing was done.
  digitalWrite(lcdEnablePins[currentLCD], DIGIT_CS_ACTIVE_LEVEL);
#endif
}

bool ChipSelect::isSecondsOnes()
{
#ifndef CS_DIRECT_GPIO
  return ((digits_map & SECONDS_ONES_MAP) > 0);
#else
  return true;
#endif
}

bool ChipSelect::isSecondsTens()
{
#ifndef CS_DIRECT_GPIO
  return ((digits_map & SECONDS_TENS_MAP) > 0);
#else
  return true;
#endif
}

bool ChipSelect::isMinutesOnes()
{
#ifndef CS_DIRECT_GPIO
  return ((digits_map & MINUTES_ONES_MAP) > 0);
#else
  return true;
#endif
}

bool ChipSelect::isMinutesTens()
{
#ifndef CS_DIRECT_GPIO
  return ((digits_map & MINUTES_TENS_MAP) > 0);
#else
  return true;
#endif
}

bool ChipSelect::isHoursOnes()
{
#ifndef CS_DIRECT_GPIO
  return ((digits_map & HOURS_ONES_MAP) > 0);
#else
  return true;
#endif
}

bool ChipSelect::isHoursTens()
{
#ifndef CS_DIRECT_GPIO
  return ((digits_map & HOURS_TENS_MAP) > 0);
#else
  return true;
#endif
}

void ChipSelect::enableAllCSPins()
{
#ifdef CS_DIRECT_GPIO
  // enable each LCD
  for (int i = 0; i < numLCDs; ++i)
  {
    digitalWrite(lcdEnablePins[i], DIGIT_CS_ACTIVE_LEVEL);
  }
#endif
}

void ChipSelect::disableAllCSPins()
{
#ifdef CS_DIRECT_GPIO
  // disable each LCD
  for (int i = 0; i < numLCDs; ++i)
  {
    digitalWrite(lcdEnablePins[i], DIGIT_CS_INACTIVE_LEVEL);
  }
#endif
}

void ChipSelect::enableDigitCSPins(uint8_t digit)
{
#ifdef CS_DIRECT_GPIO
  // enable the LCD for the given digit
  digitalWrite(lcdEnablePins[digit], DIGIT_CS_ACTIVE_LEVEL);
#endif
}

void ChipSelect::disableDigitCSPins(uint8_t digit)
{
#ifdef CS_DIRECT_GPIO
  // disable the LCD for the given digit
  digitalWrite(lcdEnablePins[digit], DIGIT_CS_INACTIVE_LEVEL);
#endif
}

void ChipSelect::setEnabled(bool enabled)
{
#if defined(DIM_WITH_ENABLE_PIN_PWM)
  // Handled via ProcessUpdatedDimming()/ledcWrite - nothing to do here directly
  (void)enabled;
#elif defined(TFT_ENABLE_PIN) && TFT_ENABLE_PIN >= 0
  digitalWrite(TFT_ENABLE_PIN, enabled ? ACTIVATEDISPLAYS : DEACTIVATEDISPLAYS);
#else
  // Fallback, setEnabled is a no-op for hardware without a defined TFT_ENABLE_PIN, but we still want to be able to call it without #ifdefs in the main code.
  (void)enabled;
#endif
}

void ChipSelect::setDim(uint32_t duty)
{
  (void)duty; // no-op: software alpha dimming is used for non-MarvelTubesMini variants. Applied in the image drawing function.
}

#endif // !HARDWARE_MARVELTUBESMINI_CLOCK
