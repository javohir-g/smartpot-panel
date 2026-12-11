

#include "info_panel.h"
#include "config.h"
#include "plant.h"
#include "emotions.h"
#include "weather.h"
#include "ui_icons.h"
#include "web.h"
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>

namespace info {

static const int Y0 = FACE_AREA_Y + FACE_AREA_H;   
static const int W = 170, H = 320 - Y0;            
static const int P_WATERING = 100;                 

static constexpr uint16_t RGB(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
static const uint16_t C_BG = 0, C_TILE = RGB(28, 28, 30), C_TRACK = RGB(58, 58, 60),
  C_GRAY = RGB(142, 142, 147), C_DIM = RGB(99, 99, 102), C_WHITE = 0xFFFF, C_DOT = RGB(72, 72, 74),
  C_BLUE = RGB(10, 132, 255), C_GREEN = RGB(48, 209, 88), C_ORANGE = RGB(255, 159, 10),
  C_RED = RGB(255, 69, 58), C_YELLOW = RGB(255, 214, 10), C_TEAL = RGB(100, 210, 255);

static TFT_eSprite* spr = nullptr;
static int cur = P_SENSORS, shown = -1, rotS = 10;
static uint8_t mask = (1 << P_COUNT) - 1;          
static uint32_t lastDraw = 0, pageAt = 0, pumpTotal = 1;
static bool wasPumping = false;

const char* pageName(int p) {
  static const char* n[] = {"Sensors", "Clock", "Weather", "Plant", "Battery", "Wi-Fi"};
  return (p >= 0 && p < P_COUNT) ? n[p] : "";
}

void begin() {
  Preferences p; p.begin("ui", true);
  cur = constrain(p.getInt("page", 0), 0, P_COUNT - 1);
  rotS = p.getInt("rot", 10);
  mask = p.getUChar("mask", (1 << P_COUNT) - 1);
  p.end();
}
static void save() {
  Preferences p; p.begin("ui", false);
  p.putInt("page", cur); p.putInt("rot", rotS); p.putUChar("mask", mask); p.end();
}
int page() { return cur; }
int rotate() { return rotS; }
void setPage(int p) { if (p < 0 || p >= P_COUNT) return; cur = p; pageAt = millis(); save(); }
void setRotate(int s) { rotS = constrain(s, 0, 3600); save(); }
void setMask(uint8_t m) { mask = m & ((1 << P_COUNT) - 1); save(); }
uint8_t pageMask() { return mask; }
static int following(int p) {
  for (int i = 0; i < P_COUNT; i++) {
    p = (p + 1) % P_COUNT;
    if (!(mask >> p & 1)) continue;                        
    if (p == P_WEATHER && !weather::available()) continue;  
    if (p == P_BATTERY && !plant::readings().batOk) continue; 
    return p;
  }
  return p;
}
void nextPage() { cur = following(cur); pageAt = millis(); }





static const PixGlyph* glyph(char c) {
  c = toupper((unsigned char)c);
  for (int i = 0; i < PIX_FONT_N; i++) if (PIX_FONT[i].c == c) return &PIX_FONT[i];
  return nullptr;
}
static int textW(const String& s, int sc) {
  int w = 0;
  for (size_t i = 0; i < s.length(); i++) {
    const PixGlyph* g = glyph(s[i]);
    w += (g ? g->w + 1 : 3) * sc + (i + 1 < s.length() ? sc : 0);
  }
  return w;
}
static void text(const String& s, int x, int y, int sc, uint16_t c, uint8_t align = 1) {
  if (align) x -= textW(s, sc) / (align == 1 ? 2 : 1);
  for (size_t i = 0; i < s.length(); i++) {
    const PixGlyph* g = glyph(s[i]);
    if (g)
      for (int r = 0; r < 7; r++) {
        uint8_t b = g->rows[r] << 3; b |= b >> 1;          
        for (int k = 0; k <= g->w; k++)
          if (b & (0x80 >> k)) spr->fillRect(x + k * sc, y + r * sc, sc, sc, c);
      }
    x += ((g ? g->w + 1 : 3) + 1) * sc;
  }
}


static void icon(const PixIcon& ic, int x, int y, int s, uint16_t c) {
  for (int r = 0; r < ic.h; r++)
    for (int k = 0; k < ic.w; k++) {
      char ch = ic.rows[r][k];
      if (ch == '.') continue;
      spr->fillRect(x + k * s, y + r * s, s, s, ch == '#' ? c : icPal(ch));
    }
}
static void iconC(const PixIcon& ic, int cx, int y, int s, uint16_t c) { icon(ic, cx - ic.w * s / 2, y, s, c); }

static void bar(int x, int y, int w, int h, float pct, uint16_t c) {
  spr->fillSmoothRoundRect(x, y, w, h, h / 2, C_TRACK, C_BG);
  int fw = isnan(pct) ? 0 : (int)(w * constrain(pct, 0.f, 100.f) / 100);
  if (fw >= h) spr->fillSmoothRoundRect(x, y, fw, h, h / 2, c, C_TRACK);
}


static void weatherIcon(int cx, int y, int s, int code, bool day, uint16_t tint = 0) {
  int x = cx - 8 * s;
  auto at = [&](const PixIcon& ic, int dx, int dy, uint16_t c) { icon(ic, x + dx * s, y + dy * s, s, tint ? tint : c); };
  auto px = [&](int dx, int dy, uint16_t c) { spr->fillRect(x + dx * s, y + dy * s, s, s, tint ? tint : c); };
  if (code == 0) { if (day) at(IC_SUN, 2, 1, C_YELLOW); else at(IC_MOON, 3, 1, C_WHITE); return; }
  if (code <= 2) {
    if (day) at(IC_SUN, 5, 0, C_YELLOW); else at(IC_MOON, 6, 0, C_WHITE);
    at(IC_CLOUD, 0, 5, C_WHITE); return;
  }
  if (code == 45 || code == 48) {
    for (int i = 0; i < 4; i++) spr->fillRect(x + (i % 2) * 2 * s, y + (2 + i * 3) * s, (14 - (i % 2) * 2) * s, s * 2, tint ? tint : C_GRAY);
    return;
  }
  at(IC_CLOUD, 0, 1, code == 3 ? C_GRAY : C_WHITE);
  if (code == 3) return;
  if (code >= 95) { at(IC_BOLT, 6, 8, C_YELLOW); return; }
  bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  for (int i = 0; i < 3; i++) {
    int dx = 3 + i * 5;
    if (snow) { px(dx, 10, C_WHITE); px(dx - 1, 12, C_WHITE); }
    else { px(dx, 10, C_TEAL); px(dx - 1, 11, C_TEAL); px(dx - 2, 12, C_TEAL); }
  }
}

static String deg(float v) {                        
  int t = (int)lroundf(v);
  return (t < 0 ? String("~") + String(-t) : String(t)) + "^";
}



static void tile(int i, const PixIcon& ic, uint16_t tint, const String& value, uint16_t vc) {
  int x = i < 2 ? 6 + i * 82 : 47, y = 2 + (i / 2) * 68;
  iconC(ic, x + 38, y + 7 + (13 - ic.h), 2, tint);           
  text(value, x + 38, y + 38, 3, vc);
}

static void pageSensors() {
  const Readings& r = plant::readings();
  const Settings& s = plant::settings();
  float soil = r.soilOk ? r.soilPct : NAN;
  uint16_t c = isnan(soil) ? C_DIM : soil < s.thresholdPct ? C_RED
             : (soil < s.thresholdPct + MOOD_NEUTRAL_MARGIN || soil >= MOOD_SOIL_TOO_WET) ? C_ORANGE : C_WHITE;
  tile(0, IC_DROP, C_BLUE, isnan(soil) ? "--" : String((int)lroundf(soil)) + "%", c);

  c = isnan(r.tempC) ? C_DIM : (r.tempC >= MOOD_TEMP_HOT || r.tempC <= MOOD_TEMP_COLD) ? C_RED : C_WHITE;
  tile(1, IC_THERMO, C_ORANGE, isnan(r.tempC) ? "--" : deg(r.tempC), c);

  c = isnan(r.airHumPct) ? C_DIM : r.airHumPct < MOOD_AIR_DRY ? C_ORANGE : C_WHITE;
  tile(2, IC_WIND, C_TEAL, isnan(r.airHumPct) ? "--" : String((int)lroundf(r.airHumPct)) + "%", c);
}

static void pageClock() {
  static const char* MON[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  String tm = "--:--", date = "--";
  bool ok = weather::timeOk();
  if (ok) {
    time_t now = time(nullptr); struct tm t; localtime_r(&now, &t);
    char b[8]; snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min); tm = b;
    date = String(t.tm_mday) + " " + MON[t.tm_mon];
  }
  text(tm, 85, 24, 5, ok ? C_WHITE : C_DIM);
  int w = IC_CAL.w * 2 + 10 + textW(date, 3), x = 85 - w / 2;
  icon(IC_CAL, x, 91, 2, C_ORANGE);
  text(date, x + IC_CAL.w * 2 + 10, 89, 3, ok ? C_WHITE : C_DIM, 0);
}

static void pageWeather() {
  const WeatherNow& w = weather::now();
  if (!weather::available()) {
    weatherIcon(85, 8, 4, 2, true, C_DIM);
    text("SET CITY", 85, 84, 2, C_GRAY);
    text("IN WEB PANEL", 85, 104, 2, C_GRAY);
    return;
  }
  weatherIcon(85, 8, 4, w.ok ? w.code : 3, w.ok ? w.day : true, w.ok ? 0 : C_DIM);
  text(w.ok ? deg(w.temp) : String("--^"), 85, 74, 6, w.ok ? C_WHITE : C_DIM);
}

static void pagePlant() {
  const Readings& r = plant::readings();
  float soil = r.soilOk ? r.soilPct : NAN;
  icon(IC_DROP, 10, 56, 2, C_BLUE);
  bar(36, 64, 58, 12, soil, C_BLUE);
  text(isnan(soil) ? String("--") : String((int)lroundf(soil)) + "%", 164, 60, 3, isnan(soil) ? C_DIM : C_WHITE, 2);
}

static void pageBattery() {
  const Readings& r = plant::readings();
  const int bw = 96, bh = 48, x = (W - bw - 8) / 2, y = 8, t = 4;   
  float pct = r.batOk ? r.batPct : NAN;
  uint16_t c = isnan(pct) ? C_DIM : pct < 20 ? C_RED : pct < 50 ? C_YELLOW : C_GREEN;
  uint16_t frame = isnan(pct) ? C_DIM : C_WHITE;
  spr->fillRect(x, y, bw, bh, frame);
  spr->fillRect(x + t, y + t, bw - 2 * t, bh - 2 * t, C_BG);
  spr->fillRect(x + bw, y + 14, 8, bh - 28, frame);
  if (!isnan(pct)) {                                 
    int iw = bw - 4 * t, seg = (int)ceilf(pct / 10), sw = iw / 10;
    for (int i = 0; i < seg; i++) spr->fillRect(x + 2 * t + i * sw, y + 2 * t, sw - 2, bh - 4 * t, c);
  }
  if (isnan(pct)) { text("NO BATTERY", 85, 76, 2, C_GRAY); return; }
  text(String((int)lroundf(pct)) + "%", 85, 68, 5, C_WHITE);
  text(String(r.batV, 2) + "V", 85, 114, 2, C_GRAY);
}

static void pageWifi() {
  bool on = web::online();
  int rssi = on ? WiFi.RSSI() : -127;
  int lvl = !on ? 0 : rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
  for (int i = 0; i < 4; i++) {                      
    int h = 12 + i * 10;
    spr->fillRect(52 + i * 18, 50 - h, 12, h, i < lvl ? (lvl == 1 ? C_ORANGE : C_WHITE) : C_TRACK);
  }
  if (!on) { text("NO WI-FI", 85, 64, 3, C_RED); text("RECONNECTING", 85, 98, 2, C_GRAY); return; }
  String ss = WiFi.SSID(); ss.toUpperCase();
  while (ss.length() > 1 && textW(ss, 2) > 160) ss.remove(ss.length() - 1);
  text(ss, 85, 62, 2, C_WHITE);
  String ip = WiFi.localIP().toString();
  text(ip, 85, 86, textW(ip, 2) > 164 ? 1 : 2, C_GRAY);
  text(String(rssi) + " DBM", 85, 110, 2, C_DIM);
}

static void pageWatering() {
  iconC(IC_DROP, 85, 4, 4, C_BLUE);
  text("WATERING", 85, 68, 3, C_WHITE);
  float done = 100.f * (1.f - plant::pumpLeftMs() / (float)pumpTotal);
  bar(15, 102, 140, 12, done, C_BLUE);
}

static void dots() {                       
  int list[P_COUNT], n = 0;
  for (int i = 0; i < P_COUNT; i++) if ((mask >> i & 1) || i == cur) list[n++] = i;
  if (n < 2) return;
  for (int k = 0; k < n; k++)
    spr->fillSmoothCircle(85 + (k * 2 - (n - 1)) * 6, 143, 3, list[k] == cur ? C_WHITE : C_DOT, C_BG);
}

void draw(TFT_eSPI& tft, bool force) {
  uint32_t now = millis();
  bool pumping = plant::pumping();
  if (pumping && !wasPumping) pumpTotal = max<uint32_t>(plant::pumpLeftMs(), 1);
  if (!pumping && wasPumping) pageAt = now;
  wasPumping = pumping;
  if (!pumping && rotS > 0 && now - pageAt >= rotS * 1000UL) nextPage();

  int want = pumping ? P_WATERING : cur;
  bool changed = want != shown;
  if (!force && !changed && now - lastDraw < (pumping ? 200u : 1000u)) return;
  lastDraw = now;
  if (!spr) {
    spr = new TFT_eSprite(&tft);
    if (!spr->createSprite(W, H)) { Serial.println("info: нет памяти под спрайт"); delete spr; spr = nullptr; return; }
  }
  spr->fillSprite(C_BG);
  switch (want) {
    case P_SENSORS:  pageSensors(); break;
    case P_CLOCK:    pageClock(); break;
    case P_WEATHER:  pageWeather(); break;
    case P_PLANT:    pagePlant(); break;
    case P_BATTERY:  pageBattery(); break;
    case P_WIFI:     pageWifi(); break;
    default:         pageWatering(); break;
  }
  if (!pumping) dots();

  if (changed && !force && shown >= 0) {          
    for (int k = 1; k <= 8; k++) {
      float e = 1 - powf(1 - k / 8.f, 3);
      spr->pushSprite((int)(W * (1 - e)), Y0);
      delay(12);
    }
  } else spr->pushSprite(0, Y0);
  shown = want;
}

}  
