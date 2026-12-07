#include "CountdownMode.h"

#ifdef COUNTDOWN_MODE

#define COUNTDOWN_RESYNC_TOLERANCE_MS 1000
#define COUNTDOWN_FRAME_MS 40        // outer tube fill rate, 25 fps
#define COUNTDOWN_DIGIT_BUDGET_MS 12 // max time per loop spent on loading/pushing digit images
#define COUNTDOWN_PUSH_ROWS 80
#define COUNTDOWN_MIN_INTENSITY 0.1f

// Exit: amber (HA hue 30, s 100). Entry: red (hue 0).
#define COUNTDOWN_EXIT_RGB 0xFF8000
#define COUNTDOWN_ENTRY_RGB 0xFF0000

// ---- Pulse timing (outer tubes 1 & 6 and LED backlight, always in sync) ----
// Tiers by seconds left:  slow    > MEDIUM_AT_SEC
//                         medium  FAST_AT_SEC+1 .. MEDIUM_AT_SEC
//                         fast   <= FAST_AT_SEC
#define COUNTDOWN_PULSE_MEDIUM_AT_SEC 30
#define COUNTDOWN_PULSE_FAST_AT_SEC 10

#define COUNTDOWN_EXIT_PERIOD_SLOW_MS 2000 // exit (amber)
#define COUNTDOWN_EXIT_PERIOD_MEDIUM_MS 1000
#define COUNTDOWN_EXIT_PERIOD_FAST_MS 500

#define COUNTDOWN_ENTRY_PERIOD_SLOW_MS 1200 // entry (red)
#define COUNTDOWN_ENTRY_PERIOD_MEDIUM_MS 800
#define COUNTDOWN_ENTRY_PERIOD_FAST_MS 500

// Tubes 2-5 in drawing priority order: S ones, S tens, M ones, M tens.
static const uint8_t countdownTubes[4] = {SECONDS_TENS, MINUTES_ONES, MINUTES_TENS, HOURS_ONES};

void CountdownMode::begin(TFTs *tfts, Backlights *backlights)
{
  _tfts = tfts;
  _backlights = backlights;
}

const char *CountdownMode::getModeStr()
{
  switch (_mode)
  {
  case exit_delay:
    return "exit";
  case entry_delay:
    return "entry";
  default:
    return "none";
  }
}

uint16_t CountdownMode::getSecondsLeft()
{
  if (!isActive())
    return 0;
  int32_t left = (int32_t)(_endMillis - millis());
  if (left <= 0)
    return 0;
  return (left + 999) / 1000;
}

void CountdownMode::start(mode_t mode, uint32_t duration_ms)
{
  if (mode == none || duration_ms == 0 || duration_ms > COUNTDOWN_MAX_SEC * 1000UL)
  {
    Serial.printf("WARNING: Countdown start ignored (mode %d, %u ms).\n", mode, duration_ms);
    return;
  }

  uint32_t now = millis();
  if (mode == _mode)
  {
    int32_t local_ms = (int32_t)(_endMillis - now);
    if (abs(local_ms - (int32_t)duration_ms) > COUNTDOWN_RESYNC_TOLERANCE_MS)
    {
      Serial.printf("Countdown %s resync: %d ms -> %u ms.\n", getModeStr(), local_ms, duration_ms);
      _endMillis = now + duration_ms;
    }
    return; // a repeated start keeps a locally hidden countdown hidden
  }

  bool was_active = isActive();
  _mode = mode;
  _endMillis = now + duration_ms;
  Serial.printf("Countdown %s %s: %u s.\n", getModeStr(), was_active ? "mode change" : "start", (duration_ms + 999) / 1000);
  show();
}

void CountdownMode::stop()
{
  if (isActive())
    end("stop received");
}

void CountdownMode::hide()
{
  if (_showing)
  {
    Serial.println("Countdown hidden by button press.");
    restore();
  }
}

void CountdownMode::end(const char *reason)
{
  Serial.printf("Countdown %s ended: %s.\n", getModeStr(), reason);
  _mode = none;
  if (_showing)
    restore();
}

void CountdownMode::show()
{
  if (_showing)
    return; // mode change while shown: the next frame uses the new color

  _savedEnabled = _tfts->isEnabled();
  _savedDimming = _tfts->dimming;

  if (!_savedEnabled)
  {
#ifdef HARDWARE_ELEKSTUBE_CLOCK // Original EleksTube hardware and direct clones need a reinit to wake up the displays properly
    _tfts->reinit();
#else
    _tfts->enableAllDisplays();
#endif
  }
  _tfts->dimming = 255; // ignore night dimming; it's an alert
  _tfts->ProcessUpdatedDimming();

  _tfts->chip_select.setAll();
  _tfts->fillScreen(TFT_BLACK);
#ifdef CS_DIRECT_GPIO
  _tfts->chip_select.disableAllCSPins(); // setDigit() only releases the previously selected tube
#endif

  for (uint8_t i = 0; i < 4; i++)
    _shown[i] = TFTs::blanked;
  _job = -1;
  _loadingFile = 255;
  _phase = 0.5f;
  _lastPhaseMillis = millis();
  _lastFrameMillis = 0;
  _redrawClock = false;
  _showing = true;
}

void CountdownMode::restore()
{
  _showing = false;
  _tfts->CancelImageLoad();
  _loadingFile = 255;
  _job = -1;
  _backlights->clearOverride();

  _tfts->dimming = _savedDimming;
  _tfts->ProcessUpdatedDimming();
  if (_savedEnabled)
  {
    _redrawClock = true; // main loop redraws the clock (after applying a day/night change that happened meanwhile)
  }
  else
  {
    _tfts->chip_select.setAll();
    _tfts->fillScreen(TFT_BLACK);
    _tfts->disableAllDisplays();
  }
}

void CountdownMode::loop()
{
  if (!isActive())
    return;

  uint32_t now = millis();
  if ((int32_t)(_endMillis - now) <= 0)
  {
    end("reached 0");
    return;
  }
  if (!_showing)
    return;

  uint16_t seconds_left = getSecondsLeft();

  // Pulse: the period follows the seconds left every frame (so a start or resync below a threshold
  // gets the right tier at once), and the phase accumulates, so a tier change doesn't jump.
  bool entry = (_mode == entry_delay);
  uint32_t rgb = entry ? COUNTDOWN_ENTRY_RGB : COUNTDOWN_EXIT_RGB;
  uint32_t period_ms;
  if (seconds_left <= COUNTDOWN_PULSE_FAST_AT_SEC)
    period_ms = entry ? COUNTDOWN_ENTRY_PERIOD_FAST_MS : COUNTDOWN_EXIT_PERIOD_FAST_MS;
  else if (seconds_left <= COUNTDOWN_PULSE_MEDIUM_AT_SEC)
    period_ms = entry ? COUNTDOWN_ENTRY_PERIOD_MEDIUM_MS : COUNTDOWN_EXIT_PERIOD_MEDIUM_MS;
  else
    period_ms = entry ? COUNTDOWN_ENTRY_PERIOD_SLOW_MS : COUNTDOWN_EXIT_PERIOD_SLOW_MS;
  _phase += float(now - _lastPhaseMillis) / period_ms;
  _phase -= floorf(_phase);
  _lastPhaseMillis = now;

  float intensity = COUNTDOWN_MIN_INTENSITY + (1.0f - COUNTDOWN_MIN_INTENSITY) * (0.5f - 0.5f * cosf(2.0f * M_PI * _phase));
  uint8_t r = uint8_t(((rgb >> 16) & 0xFF) * intensity);
  uint8_t g = uint8_t(((rgb >> 8) & 0xFF) * intensity);
  uint8_t b = uint8_t((rgb & 0xFF) * intensity);

  _backlights->setOverride(Adafruit_NeoPixel::Color(r, g, b));

  if (now - _lastFrameMillis >= COUNTDOWN_FRAME_MS)
  {
    _lastFrameMillis = now;
    fillOuterTubes(_tfts->color565(r, g, b));
    return; // digit work in the next loop keeps each loop short
  }

  drawDigits(seconds_left, COUNTDOWN_DIGIT_BUDGET_MS);
}

// Select one tube. On direct GPIO clocks setDigit() only releases the previously selected tube.
void CountdownMode::selectTube(uint8_t digit)
{
#ifdef CS_DIRECT_GPIO
  _tfts->chip_select.disableAllCSPins();
#endif
  _tfts->chip_select.setDigit(digit);
}

// Fill tubes 1 and 6 (both outer displays) with one color.
void CountdownMode::fillOuterTubes(uint16_t color)
{
#if defined(HARDWARE_MARVELTUBESMINI_CLOCK)
  // The I2C expander selects one display at a time.
  selectTube(HOURS_TENS);
  _tfts->fillScreen(color);
  selectTube(SECONDS_ONES);
  _tfts->fillScreen(color);
#elif defined(CS_DIRECT_GPIO)
  _tfts->chip_select.disableAllCSPins();
  _tfts->chip_select.enableDigitCSPins(HOURS_TENS);
  _tfts->chip_select.enableDigitCSPins(SECONDS_ONES);
  _tfts->fillScreen(color);
  _tfts->chip_select.disableAllCSPins();
#else
  // Shift register: both displays are selected together and filled in one go.
  _tfts->chip_select.setDigitMap(HOURS_TENS_MAP | SECONDS_ONES_MAP);
  _tfts->fillScreen(color);
#endif
}

// Returns 1 when the image is in the buffer, 0 while still loading, -1 on error.
int8_t CountdownMode::loadImage(uint8_t file_index, uint32_t budget_ms)
{
  if (_tfts->IsImageInBuffer(file_index))
    return 1;
  if (_loadingFile != file_index)
  {
    _loadingFile = file_index;
    if (!_tfts->BeginImageLoad(file_index))
    {
      _loadingFile = 255;
      return -1;
    }
  }
  if (!_tfts->ContinueImageLoad(budget_ms))
    return 0;
  _loadingFile = 255;
  return _tfts->IsImageInBuffer(file_index) ? 1 : -1;
}

// Digit images don't all fit in RAM, so they are decoded into the single image buffer and pushed to
// the displays in slices of at most budget_ms, between the pulse frames.
void CountdownMode::drawDigits(uint16_t seconds_left, uint32_t budget_ms)
{
  uint8_t target[4] = {
      uint8_t(seconds_left % 10),
      uint8_t((seconds_left % 60) / 10),
      uint8_t((seconds_left / 60) % 10),
      uint8_t((seconds_left / 600) % 10)};
  uint8_t face = _tfts->current_graphic;
  uint32_t started = millis();

  while (millis() - started < budget_ms)
  {
    uint32_t budget_left = budget_ms - (millis() - started);

    if (_job >= 0 && target[_job] != _jobValue)
      _job = -1; // value changed while drawing: start over with the new one

    if (_job < 0)
    {
      for (int8_t i = 0; i < 4; i++)
      {
        if (_shown[i] != target[i])
        {
          _job = i;
          _jobValue = target[i];
          _jobPushing = false;
          break;
        }
      }
      if (_job < 0)
      {
        // Everything is up to date: preload the next seconds digit so the next tick is only a push.
        if (seconds_left > 1)
          loadImage(face * 10 + (seconds_left - 1) % 10, budget_left);
        return;
      }
    }

    uint8_t tube = countdownTubes[_job];
    if (!_jobPushing)
    {
      int8_t loaded = loadImage(face * 10 + _jobValue, budget_left);
      if (loaded == 0)
        return;
      if (loaded < 0)
      {
        // Missing or broken image: leave the tube black instead of retrying every loop.
        selectTube(tube);
        _tfts->fillScreen(TFT_BLACK);
        _shown[_job] = _jobValue;
        _job = -1;
        continue;
      }
      _jobPushing = true;
      _pushRow = 0;
    }

    selectTube(tube);
    _tfts->PushBufferRows(_pushRow, COUNTDOWN_PUSH_ROWS);
    _pushRow += COUNTDOWN_PUSH_ROWS;
    if (_pushRow >= TFT_HEIGHT)
    {
      _shown[_job] = _jobValue;
      _job = -1;
    }
  }
}

#endif // COUNTDOWN_MODE
