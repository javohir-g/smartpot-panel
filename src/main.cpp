// Умный горшок — главный файл программы.
// Здесь только setup() и loop(): они запускают остальные модули
// и по очереди дают каждому из них поработать.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "emotions.h"
#include "plant.h"
#include "web.h"
#include "wifi_setup.h"
#include "info_panel.h"
#include "weather.h"
#include "mqtt_link.h"

TFT_eSPI tft;   // экран ST7789

// ---------- Настройки времени (в миллисекундах) ----------
const unsigned long HELLO_TIME      = 3000;   // сколько показывать "привет" после включения
const unsigned long SHORT_PRESS     = 30;     // короче — это дребезг, не нажатие
const unsigned long LONG_PRESS      = 2000;   // долгое нажатие — QR для приложения
const unsigned long WIFI_RESET_TIME = 6000;   // очень долгое — сбросить Wi-Fi

// ---------- Переменные ----------
Mood mood = MOOD_HELLO;          // эмоция, которая сейчас на экране
unsigned long startTime = 0;     // когда включились (для "привет")

// кнопка
bool buttonWasPressed = false;
unsigned long pressStart = 0;

// сценки (подмигнуть, зевнуть и т.п.)
unsigned long lastGagTime = 0;
unsigned long gagPause = 10000;   // первая сценка через 10 с
int lastGag = -1;

bool faceOnScreen = false;       // нарисован ли уже фон лица

// ---------- Текущая эмоция (нужна веб-панели и MQTT) ----------

Mood currentMood() {
  return mood;
}

// Эмоция, выбранная кнопкой в приложении: держится FACE_SHOW_MS, потом снова эмоция по датчикам
Mood forcedMood = MOOD_HAPPY;
unsigned long forcedUntil = 0;

void forceMood(Mood m, unsigned long ms) {
  forcedMood = m;
  forcedUntil = millis() + ms;
  if (forcedUntil == 0) forcedUntil = 1;
  mood = m;                // сразу, чтобы горшок отправил новое состояние
}

// ---------- Выбор эмоции ----------

Mood chooseMood(unsigned long now) {
  // 0. Эмоция, выбранная в приложении
  if (forcedUntil != 0) {
    if ((long)(forcedUntil - now) > 0) return forcedMood;
    forcedUntil = 0;
  }

  // 1. Первые секунды после включения — "привет"
  if (now - startTime < HELLO_TIME) {
    return MOOD_HELLO;
  }

  // 2. Эмоция по датчикам
  return selectMood(getPlantState());
}

// ---------- Кнопка ----------

// Сенсорная кнопка TTP223: при касании на выходе HIGH
bool isButtonPressed() {
  return digitalRead(PIN_TOUCH) == HIGH;
}

void handleButton(unsigned long now) {
  bool pressed = isButtonPressed();

  // кнопку только что нажали — запоминаем время
  if (pressed && !buttonWasPressed) {
    pressStart = now;
  }

  // держат больше 6 секунд — сброс Wi-Fi (плата перезагрузится)
  if (pressed && now - pressStart > WIFI_RESET_TIME) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Wi-Fi reset", tft.width() / 2, tft.height() / 2, 4);
    forgetWifi();
  }

  // кнопку отпустили — смотрим, сколько держали
  if (!pressed && buttonWasPressed) {
    unsigned long held = now - pressStart;
    if (held > LONG_PRESS) {
      if (addressScreenShown()) {
        hideAddress();         // QR уже на экране — закрыть
      } else {
        showAddress(20000);    // QR для приложения q.pot на 20 с
      }
    } else if (held > SHORT_PRESS) {
      if (addressScreenShown()) {
        switchAddressScreen(); // QR приложения <-> QR веб-панели
      } else {
        nextPage();            // следующая страница: датчики, погода, часы
      }
    }
  }

  buttonWasPressed = pressed;
}

// ---------- Сценки ----------

void maybePlayGag(unsigned long now) {
  if (currentGag() >= 0) return;                // сценка уже идёт
  if (now - lastGagTime < gagPause) return;     // ещё рано

  if (gagAllowed(mood)) {
    // случайная сценка, но не та же, что в прошлый раз
    int g = random(gagCount());
    if (g == lastGag && gagCount() > 1) {
      g = (g + 1) % gagCount();
    }
    playGag(g);
    lastGag = g;
    Serial.print("Сценка: ");
    Serial.println(gagName(g));
  }

  lastGagTime = now;
  gagPause = gagPauseMs();      // случайная пауза до следующей сценки
}

// ---------- setup: один раз при включении ----------

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT_PULLDOWN);   // сенсорная кнопка

  tft.init();                           // экран
  tft.setRotation(SCREEN_ROTATION);
  tft.fillScreen(TFT_BLACK);

  plantBegin();        // датчики, насос, настройки
  wifiBegin();         // Wi-Fi (или точка доступа для настройки)
  webBegin();          // веб-панель
  weatherBegin();      // время и погода
  mqttBegin();         // связь с MQTT-брокером
  infoBegin();         // информационная панель на экране
}

// ---------- loop: повторяется бесконечно ----------

void loop() {
  unsigned long now = millis();

  // 1. Каждый модуль делает свой короткий шаг
  wifiLoop();
  webLoop();
  weatherLoop();
  mqttLoop();
  plantUpdate(now);      // датчики и автополив

  // 2. Кнопка
  handleButton(now);

  // 3. Служебный экран (QR-код настройки, адрес панели) — тогда лицо не рисуем
  if (drawWifiScreen(tft)) {
    faceOnScreen = false;
    startTime = now;       // после служебного экрана снова скажем "привет"
    delay(10);
    return;
  }

  // 4. Выбираем эмоцию
  Mood newMood = chooseMood(now);
  if (newMood != mood) {
    mood = newMood;
    Serial.print("Эмоция: ");
    Serial.println(moodName(mood));
  }

  // 5. Иногда играем сценку
  maybePlayGag(now);

  // 6. Рисуем экран
  if (!faceOnScreen) {
    tft.fillScreen(TFT_BLACK);
    resetMoodScreen();
    infoDraw(tft, true);
    faceOnScreen = true;
  }
  drawMood(tft, mood, now / 1000.0);
  infoDraw(tft, false);

  delay(10);
}
