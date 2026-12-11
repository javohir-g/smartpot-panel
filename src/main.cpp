#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "emotions.h"
#include "plant.h"
#include "web.h"
#include "info_panel.h"
#include "weather.h"
#include "mqtt_link.h"

TFT_eSPI tft;

static const uint32_t DEMO_STEP_MS   = 5000;
static const uint32_t MANUAL_HOLD_MS = 30000;
static const uint32_t HELLO_MS       = 3000;

static Mood mood = MOOD_HELLO, manualMood = MOOD_HELLO;
static uint32_t lastStep = 0, manualUntil = 0, bootAt = 0;
static bool manual = false, lastBtn = HIGH;
static uint32_t btnDown = 0, nextGagAt = 0;
static int lastGag = -1;

Mood currentMood() { return mood; }
bool demoMode() { return !plant::anySensor(); }
void showMoodFor(Mood m, uint32_t ms) { manual = true; manualMood = m; manualUntil = millis() + ms; }

static Mood pickMood(uint32_t now) {
  if (manual && (int32_t)(now - manualUntil) < 0) return manualMood;
  manual = false;
  if (now - bootAt < HELLO_MS) return MOOD_HELLO;
  if (!demoMode()) return selectMood(plant::state());
  if (now - lastStep >= DEMO_STEP_MS) { lastStep = now; return (Mood)((mood + 1) % MOOD_COUNT); }
  return mood;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  if (HAS_TOUCH) pinMode(PIN_TOUCH, INPUT_PULLDOWN);

  tft.init();
  tft.setRotation(SCREEN_ROTATION);
  tft.fillScreen(TFT_BLACK);

  Serial.println("Smart pot");
  plant::begin();
  web::begin();
  weather::begin();
  mqtt_link::begin();
  info::begin();
}

void loop() {
  uint32_t now = millis();
  web::loop();
  weather::loop();
  mqtt_link::loop();
  plant::update(now);

  
  
  bool pressed = digitalRead(PIN_BUTTON) == LOW || (HAS_TOUCH && digitalRead(PIN_TOUCH) == TOUCH_ACTIVE_LEVEL);
  bool btn = pressed ? LOW : HIGH;
  if (lastBtn == HIGH && btn == LOW) btnDown = now;
  if (btn == LOW && btnDown && now - btnDown > 6000) {        
    tft.fillScreen(TFT_BLACK); tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.drawString("Wi-Fi reset", tft.width() / 2, tft.height() / 2, 4);
    web::forgetWifi();
  }
  if (lastBtn == LOW && btn == HIGH && btnDown) {
    uint32_t held = now - btnDown; btnDown = 0;
    if (held > 2000) web::showAddress(20000);
    else if (held > 30) info::nextPage();
  }
  lastBtn = btn;

  
  static bool faceShown = false;
  if (web::drawScreen(tft)) { faceShown = false; bootAt = now; delay(10); return; }

  Mood m = pickMood(now);
  if (m != mood) { mood = m; Serial.printf("Эмоция %u: %s\n", mood, moodName(mood)); }

  
  if (!nextGagAt) nextGagAt = now + gagPauseMs();
  if (currentGag() < 0 && (int32_t)(now - nextGagAt) >= 0) {
    if (gagAllowed(mood) && !manual) {
      int g; do g = random(gagCount()); while (g == lastGag && gagCount() > 1);
      playGag(g); lastGag = g;
      Serial.printf("Сценка: %s\n", gagName(g));
    }
    nextGagAt = now + gagPauseMs();
  }

  if (!faceShown) {                       
    tft.fillScreen(TFT_BLACK);
    resetMoodScreen();
    info::draw(tft, true);
    faceShown = true;
  }
  drawMood(tft, mood, now / 1000.0f);
  info::draw(tft, false);
  delay(10);
}
