#include "config.h"
#include "emotions.h"
#include "faces_art.h"
#include <TFT_eSPI.h>
#include <math.h>

static const uint32_t BLINK_EVERY_MS = 4000, BLINK_MS = 150;

static uint8_t frameFor(Mood m, uint32_t ms) {
  const FaceAnim& a = FACE_ANIMS[m];
  if (a.blinkFrame != 255 && ms % BLINK_EVERY_MS < BLINK_MS) return a.blinkFrame;
  return a.frames[(ms / a.frameMs) % a.count];
}

static int gagIdx = -1;
static bool gagPending = false;
static uint32_t gagStart = 0;

int gagCount() { return FACE_GAG_COUNT; }
const char* gagName(int g) { return g >= 0 && g < FACE_GAG_COUNT ? FACE_GAGS[g].name : ""; }
void playGag(int g) { if (g >= 0 && g < FACE_GAG_COUNT) { gagIdx = g; gagPending = true; } }
int currentGag() { return gagIdx; }
uint32_t gagElapsedMs() { return gagIdx < 0 || gagPending ? 0 : millis() - gagStart; }
bool gagAllowed(Mood m) { return (FACE_GAG_MOOD_MASK >> m) & 1; }
uint32_t gagPauseMs() { return random(FACE_GAG_MIN_S, FACE_GAG_MAX_S + 1) * 1000UL; }

struct FaceNow { uint8_t frame; const FaceMotion* mo; uint32_t mt; };
static FaceNow faceNow(Mood m, uint32_t ms) {
  if (gagIdx >= 0) {
    if (gagPending) { gagPending = false; gagStart = ms; }
    uint32_t e = ms - gagStart, acc = 0;
    const FaceGag& g = FACE_GAGS[gagIdx];
    for (int i = 0; i < g.count; i++) {
      const FaceGagStep& st = FACE_GAG_STEPS[g.first + i];
      if (e < acc + st.ms) return {st.frame, &st.motion, e};
      acc += st.ms;
    }
    gagIdx = -1;
  }
  return {frameFor(m, ms), &FACE_MOTION[m], ms};
}

static float wave(uint8_t kind, float amp, uint16_t per, uint32_t ms) {
  if (!per || kind == FM_NONE) return 0;
  float ph = (float)(ms % per) / per;
  switch (kind) {
    case FM_SIN:    return amp * sinf(ph * 2 * PI);
    case FM_BOUNCE: return -amp * fabsf(sinf(ph * PI));
    case FM_NOD:    return ph < 0.3f ? amp * sinf(ph / 0.3f * PI) : 0;
    case FM_JITTER: {
      uint32_t h = (ms / per + 1) * 2654435761u; h ^= h >> 15;
      return amp * (float)((int)((h >> 7) % 3) - 1);
    }
  }
  return 0;
}

static const uint8_t OFF_RGB[3] = {0, 0, 0};
static face_row_t shown[FACE_ROWS]; static bool shownValid = false;
static const face_row_t ROW_MASK = FACE_COLS >= 64 ? ~(face_row_t)0 : (((face_row_t)1 << FACE_COLS) - 1);

struct Cell { int16_t x, y; uint8_t w, h; };
static Cell cells[FACE_ROWS][FACE_COLS];
static bool geomReady = false;

static void fishMap(float bx, float by, float& ox, float& oy) {
  const float hw = FACE_COLS * FACE_PITCH / 2.0f, hh = FACE_ROWS * FACE_PITCH / 2.0f;
  const float cx = FACE_AREA_W / 2.0f, cy = FACE_AREA_H / 2.0f;
  float u = (bx - cx) / hw, v = (by - cy) / hh;
  float g = (1 + FACE_FISHEYE_K) / (1 + FACE_FISHEYE_K * (u * u + v * v));
  ox = cx + (bx - cx) * g;
  oy = cy + (by - cy) * g;
}

static void initGeometry() {
  const float x0 = (FACE_AREA_W - FACE_COLS * FACE_PITCH) / 2.0f, y0 = (FACE_AREA_H - FACE_ROWS * FACE_PITCH) / 2.0f;
  for (int r = 0; r < FACE_ROWS; r++)
    for (int c = 0; c < FACE_COLS; c++) {
      float ym = y0 + (r + 0.5f) * FACE_PITCH, xm = x0 + (c + 0.5f) * FACE_PITCH, ox, oy, t;
      fishMap(x0 + c * FACE_PITCH, ym, ox, t);       int xl = (int)floorf(ox + 0.5f);
      fishMap(x0 + (c + 1) * FACE_PITCH, ym, ox, t); int xr = (int)floorf(ox + 0.5f);
      fishMap(xm, y0 + r * FACE_PITCH, t, oy);       int yt = (int)floorf(oy + 0.5f);
      fishMap(xm, y0 + (r + 1) * FACE_PITCH, t, oy); int yb = (int)floorf(oy + 0.5f);
      cells[r][c] = {(int16_t)(xl + FACE_AREA_X), (int16_t)(yt + FACE_AREA_Y), (uint8_t)max(1, xr - xl - (FACE_PITCH - FACE_LED)), (uint8_t)max(1, yb - yt - (FACE_PITCH - FACE_LED))};
    }
  geomReady = true;
}

static void drawLed(TFT_eSPI& tft, int c, int r, uint16_t color) {
  const Cell& k = cells[r][c];
  tft.fillRect(k.x, k.y, k.w, k.h, color);
}

static void composeFace(Mood m, uint32_t ms, face_row_t* out) {
  FaceNow f = faceNow(m, ms);
  const face_row_t* src = FACE_FRAMES[f.frame];
  const FaceMotion& mo = *f.mo;
  int dx = (int)lroundf(wave(mo.kindX, mo.ampX, mo.perX, f.mt));
  int dy = (int)lroundf(wave(mo.kindY, mo.ampY, mo.perY, f.mt));
  for (int r = 0; r < FACE_ROWS; r++) {
    int sr = r - dy;
    face_row_t row = (sr >= 0 && sr < FACE_ROWS) ? src[sr] : 0;
    out[r] = (dx >= 0 ? row << dx : row >> -dx) & ROW_MASK;
  }
}

void drawMood(TFT_eSPI& tft, Mood m, float t) {
  if (!geomReady) initGeometry();
  face_row_t rows[FACE_ROWS];
  composeFace(m, (uint32_t)(t * 1000), rows);
  uint16_t on  = tft.color565(FACE_COLOR[m][0], FACE_COLOR[m][1], FACE_COLOR[m][2]);
  uint16_t off = tft.color565(OFF_RGB[0], OFF_RGB[1], OFF_RGB[2]);
  static int lastMood = -1;
  if ((int)m != lastMood) { shownValid = false; lastMood = m; }
  tft.startWrite();
  if (!shownValid) {
    tft.fillRect(FACE_AREA_X, FACE_AREA_Y, FACE_AREA_W, FACE_AREA_H, off);
    memset(shown, 0, sizeof(shown)); shownValid = true;
  }
  for (int r = 0; r < FACE_ROWS; r++) {
    face_row_t diff = rows[r] ^ shown[r];
    if (!diff) continue;
    for (int c = 0; c < FACE_COLS; c++)
      if (diff & ((face_row_t)1 << c)) drawLed(tft, c, r, (rows[r] & ((face_row_t)1 << c)) ? on : off);
    shown[r] = rows[r];
  }
  tft.endWrite();
}

void resetMoodScreen() { shownValid = false; }

const char* moodName(Mood m) {
  static const char* names[MOOD_COUNT] = {
    "HAPPY", "LOVE", "NEUTRAL", "THIRSTY", "DRINKING", "TOO_WET", "HOT", "COLD",
    "DARK", "TOO_BRIGHT", "DRY_AIR", "TANK_EMPTY", "SLEEP", "ERROR", "HELLO"};
  return m < MOOD_COUNT ? names[m] : "?";
}

Mood selectMood(const PlantState& s) {
  if (s.sensorError)                                    return MOOD_ERROR;
  if (s.pumping)                                        return MOOD_DRINKING;
  if (s.justWatered)                                    return MOOD_LOVE;
  if (s.soilPct >= MOOD_SOIL_TOO_WET)                   return MOOD_TOO_WET;
  if (s.soilPct < s.thresholdPct)                       return MOOD_THIRSTY;
  if (s.tempC >= MOOD_TEMP_HOT)                         return MOOD_HOT;
  if (s.tempC <= MOOD_TEMP_COLD)                        return MOOD_COLD;
  if (s.airHumPct < MOOD_AIR_DRY)                       return MOOD_DRY_AIR;
  if (s.soilPct < s.thresholdPct + MOOD_NEUTRAL_MARGIN) return MOOD_NEUTRAL;
  return MOOD_HAPPY;
}
