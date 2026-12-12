/*
 * Clock + values layout
 *
 * Displays 1-2: hours, displays 3-4: minutes, display 5: seconds (tens on top, ones below),
 * display 6: two values (top and bottom half, e.g. outdoor and indoor temperature), received via MQTT on
 *   <root>/<device>/values/set   payload: {"top": 4.1, "bottom": "23.9"}
 * The layout is switched on/off with the "Values layout" switch in Home Assistant (stored in NVS).
 * An empty payload or no update for VALUES_TIMEOUT_MS shows "--" instead of the values.
 *
 * The values are drawn with scaled-down digit images of the active clock face, the
 * decimal point and minus sign in the face's accent color, so the style is kept.
 */

#include "TFTs.h"
#include "DisplayValues.h"
#include <Preferences.h>
#include <math.h>
#include <stdlib.h>

#define VALUES_TIMEOUT_MS (2UL * 60UL * 60UL * 1000UL) // 2 hours without update -> values shown as "--"

#define COMPOSE_BUFFER_BYTES (sizeof(uint16_t) * TFT_WIDTH * TFT_HEIGHT)

bool TFTs::ensureComposeBuffer()
{
  if (!ComposeBuffer)
    ComposeBuffer = (uint16_t(*)[TFT_WIDTH])malloc(COMPOSE_BUFFER_BYTES);
  static bool warned = false;
  if (!ComposeBuffer && !warned)
  {
    Serial.println("ERROR: not enough memory for the values layout");
    warned = true;
  }
  return ComposeBuffer != nullptr;
}

DisplayValuesSettings dispvals;

void DisplayValuesSettings::load()
{
  Preferences p;
  if (!p.begin("dispvals", true))
    return; // nothing stored yet -> defaults
  enabled = p.getBool("enabled", false);
  p.getString("top", topEntity, sizeof(topEntity));
  p.getString("bottom", bottomEntity, sizeof(bottomEntity));
  p.end();
}

void DisplayValuesSettings::save()
{
  Preferences p;
  if (!p.begin("dispvals", false))
    return;
  p.putBool("enabled", enabled);
  p.putString("top", topEntity);
  p.putString("bottom", bottomEntity);
  p.end();
}

bool TFTs::displayValuesStale()
{
  return !valsReceived || (millis() - valsLastUpdate >= VALUES_TIMEOUT_MS);
}

static inline void unpack565(uint16_t c, int &r, int &g, int &b)
{
  r = (c >> 8) & 0xF8;
  g = (c >> 3) & 0xFC;
  b = (c << 3) & 0xF8;
  r |= r >> 5;
  g |= g >> 6;
  b |= b >> 5;
}

static inline uint16_t pack565(int r, int g, int b)
{
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xFF) >> 3);
}

static inline uint16_t blend565(uint16_t bg, uint16_t fg, float a)
{
  if (a <= 0.0f)
    return bg;
  if (a >= 1.0f)
    return fg;
  int r1, g1, b1, r2, g2, b2;
  unpack565(bg, r1, g1, b1);
  unpack565(fg, r2, g2, b2);
  return pack565(r1 + (int)((r2 - r1) * a), g1 + (int)((g2 - g1) * a), b1 + (int)((b2 - b1) * a));
}

static int16_t toTenths(float v)
{
  long t = lroundf(v * 10.0f);
  if (t < -999)
    t = -999;
  if (t > 9999)
    t = 9999;
  return (int16_t)t;
}

void TFTs::setDisplayValues(bool topValid, float top, bool bottomValid, float bottom)
{
  int16_t topT = topValid ? toTenths(top) : 0;
  int16_t botT = bottomValid ? toTenths(bottom) : 0;
  if (displayValuesStale() || topValid != valTopValid || bottomValid != valBottomValid ||
      topT != valTopTenths || botT != valBottomTenths)
  {
    valsDirty = true;
  }
  valTopValid = topValid;
  valBottomValid = bottomValid;
  valTopTenths = topT;
  valBottomTenths = botT;
  valsReceived = true;
  valsLastUpdate = millis();
}

void TFTs::clearDisplayValues()
{
  valsReceived = false;
  valsDirty = true;
}

bool TFTs::valuesLayoutActive()
{
  return dispvals.enabled;
}

// Takes the bounding box of the digits and the accent color from the "8" of the current clock face.
void TFTs::analyzeClockFace()
{
  if (styleFace == current_graphic)
    return;
  styleFace = current_graphic;
  glyphX0 = 0;
  glyphY0 = 0;
  glyphX1 = TFT_WIDTH - 1;
  glyphY1 = TFT_HEIGHT - 1;
  accentColor = pack565(255, 120, 40); // fallback: warm nixie orange

  if (!LoadImageIntoBuffer(current_graphic * 10 + 8))
    return;

  int16_t x0 = TFT_WIDTH, y0 = TFT_HEIGHT, x1 = -1, y1 = -1;
  float bestScore = 0.0f;
  for (int16_t y = 0; y < TFT_HEIGHT; y++)
    for (int16_t x = 0; x < TFT_WIDTH; x++)
    {
      int r, g, b;
      unpack565(UnpackedImageBuffer[y][x], r, g, b);
      int mx = max(r, max(g, b));
      int mn = min(r, min(g, b));
      if (r + g + b > 45)
      {
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
      }
      float score = mx * (0.35f + (mx > 0 ? (float)(mx - mn) / mx : 0.0f));
      if (score > bestScore)
        bestScore = score;
    }

  if (x1 > x0 + 4 && y1 > y0 + 8)
  {
    glyphX0 = x0;
    glyphY0 = y0;
    glyphX1 = x1;
    glyphY1 = y1;
  }

  // average of the most vivid pixels -> accent color
  if (bestScore > 40.0f)
  {
    long sr = 0, sg = 0, sb = 0, n = 0;
    for (int16_t y = 0; y < TFT_HEIGHT; y++)
      for (int16_t x = 0; x < TFT_WIDTH; x++)
      {
        int r, g, b;
        unpack565(UnpackedImageBuffer[y][x], r, g, b);
        int mx = max(r, max(g, b));
        int mn = min(r, min(g, b));
        float score = mx * (0.35f + (mx > 0 ? (float)(mx - mn) / mx : 0.0f));
        if (score >= bestScore * 0.85f)
        {
          sr += r;
          sg += g;
          sb += b;
          n++;
        }
      }
    if (n > 0)
      accentColor = pack565(sr / n, sg / n, sb / n);
  }
}

// Downscale (box filter) the digit bounding box of the image buffer into dst (dw x dh, row stride "stride").
void TFTs::scaleBufferInto(uint16_t *dst, int16_t stride, int16_t dw, int16_t dh)
{
  const float gw = glyphX1 - glyphX0 + 1;
  const float gh = glyphY1 - glyphY0 + 1;
  for (int16_t y = 0; y < dh; y++)
  {
    int16_t sy0 = glyphY0 + (int16_t)(y * gh / dh);
    int16_t sy1 = glyphY0 + (int16_t)((y + 1) * gh / dh);
    if (sy1 <= sy0)
      sy1 = sy0 + 1;
    for (int16_t x = 0; x < dw; x++)
    {
      int16_t sx0 = glyphX0 + (int16_t)(x * gw / dw);
      int16_t sx1 = glyphX0 + (int16_t)((x + 1) * gw / dw);
      if (sx1 <= sx0)
        sx1 = sx0 + 1;
      long sr = 0, sg = 0, sb = 0, n = 0;
      for (int16_t sy = sy0; sy < sy1 && sy < TFT_HEIGHT; sy++)
        for (int16_t sx = sx0; sx < sx1 && sx < TFT_WIDTH; sx++)
        {
          int r, g, b;
          unpack565(UnpackedImageBuffer[sy][sx], r, g, b);
          sr += r;
          sg += g;
          sb += b;
          n++;
        }
      dst[y * stride + x] = n > 0 ? pack565(sr / n, sg / n, sb / n) : 0;
    }
  }
}

// Seconds: the ten digits are scaled once per clock face and kept in RAM, so a redraw every second is cheap.
void TFTs::buildSecondsCache()
{
  analyzeClockFace();
  if (secCache && secCacheFace == current_graphic)
    return;
  const float ratio = (float)(glyphY1 - glyphY0 + 1) / (float)(glyphX1 - glyphX0 + 1);
  int16_t h = TFT_HEIGHT / 2 - 4;
  int16_t w = (int16_t)lroundf(h / ratio);
  if (w > TFT_WIDTH - 2)
  {
    w = TFT_WIDTH - 2;
    h = (int16_t)lroundf(w * ratio);
  }
  if (secCache)
  {
    free(secCache);
    secCache = nullptr;
  }
  secCache = (uint16_t *)malloc((size_t)w * h * 10 * sizeof(uint16_t));
  if (!secCache)
    return;
  secW = w;
  secH = h;
  for (uint8_t d = 0; d < 10; d++)
  {
    if (LoadImageIntoBuffer(current_graphic * 10 + d))
      scaleBufferInto(secCache + (size_t)d * w * h, w, w, h);
    else
      memset(secCache + (size_t)d * w * h, 0, (size_t)w * h * sizeof(uint16_t));
  }
  secCacheFace = current_graphic;
}

void TFTs::drawSeconds(uint8_t seconds)
{
  if (!ensureComposeBuffer())
    return;
  buildSecondsCache();
  memset(ComposeBuffer, 0, COMPOSE_BUFFER_BYTES);
  const int16_t half = TFT_HEIGHT / 2;
  if (secCache)
  {
    uint8_t d[2] = {(uint8_t)(seconds / 10), (uint8_t)(seconds % 10)};
    for (uint8_t i = 0; i < 2; i++)
    {
      int16_t x0 = (TFT_WIDTH - secW) / 2;
      int16_t y0 = i * half + (half - secH) / 2;
      const uint16_t *src = secCache + (size_t)d[i] * secW * secH;
      for (int16_t y = 0; y < secH; y++)
        memcpy(&ComposeBuffer[y0 + y][x0], src + (size_t)y * secW, secW * sizeof(uint16_t));
    }
  }
  else // not enough memory for the cache: scale directly (slower)
  {
    const float ratio = (float)(glyphY1 - glyphY0 + 1) / (float)(glyphX1 - glyphX0 + 1);
    int16_t h = half - 4, w = (int16_t)lroundf(h / ratio);
    if (w > TFT_WIDTH - 2)
    {
      w = TFT_WIDTH - 2;
      h = (int16_t)lroundf(w * ratio);
    }
    composeGlyph(seconds / 10, (TFT_WIDTH - w) / 2, (half - h) / 2, w, h);
    composeGlyph(seconds % 10, (TFT_WIDTH - w) / 2, half + (half - h) / 2, w, h);
  }
  for (int16_t x = TFT_WIDTH / 5; x < TFT_WIDTH - TFT_WIDTH / 5; x++)
    ComposeBuffer[half][x] = blend565(ComposeBuffer[half][x], accentColor, 0.35f);
  pushComposeBuffer();
}

// Downscale (box filter) the digit image "value" of the current face into the compose buffer.
void TFTs::composeGlyph(uint8_t value, int16_t dx, int16_t dy, int16_t dw, int16_t dh)
{
  if (dw <= 0 || dh <= 0)
    return;
  if (!LoadImageIntoBuffer(current_graphic * 10 + value))
    return;
  const float gw = glyphX1 - glyphX0 + 1;
  const float gh = glyphY1 - glyphY0 + 1;
  for (int16_t y = 0; y < dh; y++)
  {
    int16_t ty = dy + y;
    if (ty < 0 || ty >= TFT_HEIGHT)
      continue;
    int16_t sy0 = glyphY0 + (int16_t)(y * gh / dh);
    int16_t sy1 = glyphY0 + (int16_t)((y + 1) * gh / dh);
    if (sy1 <= sy0)
      sy1 = sy0 + 1;
    for (int16_t x = 0; x < dw; x++)
    {
      int16_t tx = dx + x;
      if (tx < 0 || tx >= TFT_WIDTH)
        continue;
      int16_t sx0 = glyphX0 + (int16_t)(x * gw / dw);
      int16_t sx1 = glyphX0 + (int16_t)((x + 1) * gw / dw);
      if (sx1 <= sx0)
        sx1 = sx0 + 1;
      long sr = 0, sg = 0, sb = 0, n = 0;
      for (int16_t sy = sy0; sy < sy1 && sy < TFT_HEIGHT; sy++)
        for (int16_t sx = sx0; sx < sx1 && sx < TFT_WIDTH; sx++)
        {
          int r, g, b;
          unpack565(UnpackedImageBuffer[sy][sx], r, g, b);
          sr += r;
          sg += g;
          sb += b;
          n++;
        }
      if (n > 0)
        ComposeBuffer[ty][tx] = pack565(sr / n, sg / n, sb / n);
    }
  }
}

// Anti-aliased capsule from (ax,ay) to (bx,by) with radius r and a soft glow, in the accent color.
void TFTs::composeShape(float ax, float ay, float bx, float by, float r)
{
  const float glow = r * 0.9f + 2.0f;
  int16_t xmin = (int16_t)floorf(min(ax, bx) - r - glow), xmax = (int16_t)ceilf(max(ax, bx) + r + glow);
  int16_t ymin = (int16_t)floorf(min(ay, by) - r - glow), ymax = (int16_t)ceilf(max(ay, by) + r + glow);
  const float vx = bx - ax, vy = by - ay, len2 = vx * vx + vy * vy;
  for (int16_t y = max<int16_t>(ymin, 0); y <= min<int16_t>(ymax, TFT_HEIGHT - 1); y++)
    for (int16_t x = max<int16_t>(xmin, 0); x <= min<int16_t>(xmax, TFT_WIDTH - 1); x++)
    {
      float px = x + 0.5f - ax, py = y + 0.5f - ay;
      float t = len2 > 0 ? (px * vx + py * vy) / len2 : 0.0f;
      t = t < 0 ? 0 : (t > 1 ? 1 : t);
      float ddx = px - t * vx, ddy = py - t * vy;
      float d = sqrtf(ddx * ddx + ddy * ddy);
      float core = r + 0.5f - d;
      float halo = 0.4f * (1.0f - (d - r) / glow);
      float a = max(core, halo);
      if (a > 0)
        ComposeBuffer[y][x] = blend565(ComposeBuffer[y][x], accentColor, a > 1 ? 1 : a);
    }
}

void TFTs::pushComposeBuffer()
{
  bool oldSwapBytes = getSwapBytes();
  setSwapBytes(true);
  pushImage(0, 0, TFT_WIDTH, TFT_HEIGHT, reinterpret_cast<uint16_t *>(ComposeBuffer));
  setSwapBytes(oldSwapBytes);
}

// One value inside an area of the compose buffer: [-]digits . decimal   (or "--" when invalid)
void TFTs::composeValue(int16_t areaY, int16_t areaH, bool valid, int16_t tenths)
{
  const float ratio = (float)(glyphY1 - glyphY0 + 1) / (float)(glyphX1 - glyphX0 + 1); // height / width
  const float maxW = TFT_WIDTH - 2;
  const float maxH = areaH - 4;
  const float gap = 1.0f;

  if (!valid)
  {
    float dw = min(maxW / 2.6f, maxH / ratio);
    float dh = dw * ratio;
    float barW = dw * 0.8f, r = max(1.5f, dw * 0.09f);
    float x = (TFT_WIDTH - (2 * barW + dw * 0.4f)) / 2.0f;
    float y = areaY + areaH / 2.0f;
    (void)dh;
    composeShape(x + r, y, x + barW - r, y, r);
    x += barW + dw * 0.4f;
    composeShape(x + r, y, x + barW - r, y, r);
    return;
  }

  bool negative = tenths < 0;
  int16_t absT = negative ? -tenths : tenths;
  int16_t whole = absT / 10;
  uint8_t decimal = absT % 10;
  uint8_t wholeDigits[3];
  uint8_t n = 0;
  if (whole >= 100)
    wholeDigits[n++] = (whole / 100) % 10;
  if (whole >= 10)
    wholeDigits[n++] = (whole / 10) % 10;
  wholeDigits[n++] = whole % 10;

  const float minusU = negative ? 0.6f : 0.0f; // widths in units of a digit width
  const float dotU = 0.38f;
  const float decU = 0.62f;
  const float units = n + minusU + dotU + decU;
  const int gaps = n + (negative ? 1 : 0) + 1;
  float dw = min((maxW - gaps * gap) / units, maxH / ratio);
  float dh = dw * ratio;

  float total = units * dw + gaps * gap;
  float x = (TFT_WIDTH - total) / 2.0f;
  float top = areaY + (areaH - dh) / 2.0f;
  float baseline = top + dh;

  if (negative)
  {
    float r = max(1.5f, dw * 0.08f);
    float y = top + dh * 0.5f;
    composeShape(x + r, y, x + minusU * dw - r, y, r);
    x += minusU * dw + gap;
  }
  for (uint8_t i = 0; i < n; i++)
  {
    composeGlyph(wholeDigits[i], (int16_t)lroundf(x), (int16_t)lroundf(top), (int16_t)lroundf(dw), (int16_t)lroundf(dh));
    x += dw + gap;
  }
  {
    float r = max(1.6f, dw * 0.11f);
    composeShape(x + dotU * dw / 2.0f, baseline - r - dh * 0.06f, x + dotU * dw / 2.0f, baseline - r - dh * 0.06f, r);
    x += dotU * dw + gap;
  }
  float sw = decU * dw, sh = decU * dh;
  composeGlyph(decimal, (int16_t)lroundf(x), (int16_t)lroundf(baseline - sh), (int16_t)lroundf(sw), (int16_t)lroundf(sh));
}

void TFTs::drawValues()
{
  if (!ensureComposeBuffer())
    return;
  analyzeClockFace();
  memset(ComposeBuffer, 0, COMPOSE_BUFFER_BYTES);
  const int16_t half = TFT_HEIGHT / 2;
  bool stale = displayValuesStale();
  valsDrawnStale = stale;
  composeValue(0, half, valTopValid && !stale, valTopTenths);
  composeValue(half, half, valBottomValid && !stale, valBottomTenths);
  // thin divider in the accent color
  for (int16_t x = TFT_WIDTH / 5; x < TFT_WIDTH - TFT_WIDTH / 5; x++)
    ComposeBuffer[half][x] = blend565(ComposeBuffer[half][x], accentColor, 0.35f);
  pushComposeBuffer();
  valsDirty = false;
}
