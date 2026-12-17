// Wi-Fi горшка.
//
// Первое включение: горшок не знает пароль от домашней сети. Он сам создаёт
// точку доступа "SmartPot" и показывает на экране QR-код. Телефон сканирует QR,
// подключается к горшку, открывает страницу настройки и выбирает домашнюю сеть.
// Горшок запоминает её во флеш-памяти и дальше подключается сам.

#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <qrcode.h>
#include "wifi_setup.h"
#include "config.h"
#include "plant.h"
#include "app_pair.h"

// ---------- Состояния ----------
enum WifiState {
  WIFI_SETUP,        // сети нет: показываем QR и ждём настройку с телефона
  WIFI_CONNECTING,   // подключаемся к домашней сети
  WIFI_ONLINE        // подключены
};

// ---------- Настройки времени ----------
const unsigned long CONNECT_TIMEOUT   = 20000;    // сколько ждать подключения
const unsigned long RETRY_TIME        = 60000;    // в режиме настройки пробовать сохранённую сеть раз в минуту
const unsigned long HOTSPOT_KEEP_TIME = 120000;   // точка доступа живёт ещё 2 мин после подключения
const unsigned long ADDRESS_SHOW_TIME = 60000;    // сколько показывать QR для приложения после подключения

// ---------- Переменные ----------
DNSServer dnsServer;
WifiState wifiState = WIFI_SETUP;
String wifiName;
String wifiPassword;
String failReason;

bool hotspotOn = false;
unsigned long connectStartTime = 0;
unsigned long connectedTime = 0;
unsigned long lastRetryTime = 0;

unsigned long addressShowStart = 0;
unsigned long addressShowDuration = 0;
bool screenNeedsRedraw = true;
bool showPanelQr = false;     // false: QR для приложения, true: QR адреса веб-панели

bool forgetRequested = false;
unsigned long forgetRequestTime = 0;

// ---------- Простые функции для других модулей ----------

bool wifiOnline() {
  return wifiState == WIFI_ONLINE && WiFi.status() == WL_CONNECTED;
}

bool hotspotActive() {
  return hotspotOn;
}

String currentWifiName() {
  return wifiName;
}

String wifiFailReason() {
  return failReason;
}

String wifiStateText() {
  if (wifiState == WIFI_ONLINE) return "online";
  if (wifiState == WIFI_CONNECTING) return "connecting";
  return "setup";
}

void showAddress(uint32_t ms) {
  addressShowStart = millis();
  addressShowDuration = ms;
  showPanelQr = false;          // сначала всегда QR для приложения
  screenNeedsRedraw = true;
}

bool addressScreenShown() {
  return wifiState == WIFI_ONLINE && millis() - addressShowStart < addressShowDuration;
}

void switchAddressScreen() {
  showPanelQr = !showPanelQr;
  addressShowStart = millis();  // после переключения снова показываем полное время
  screenNeedsRedraw = true;
}

void hideAddress() {
  addressShowDuration = 0;
}

// ---------- Точка доступа ----------

void startHotspot() {
  if (hotspotOn) return;
  WiFi.mode(WIFI_AP_STA);                 // точка доступа + обычное подключение одновременно
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  // DNS отвечает на любой адрес адресом горшка: телефон сам откроет страницу настройки
  dnsServer.start(53, "*", WiFi.softAPIP());
  hotspotOn = true;
  Serial.print("Настройка Wi-Fi: сеть ");
  Serial.print(AP_SSID);
  Serial.print(", адрес http://");
  Serial.println(WiFi.softAPIP());
}

void stopHotspot() {
  if (!hotspotOn) return;
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  hotspotOn = false;
}

// ---------- Сохранение сети во флеш-памяти ----------

void loadSavedWifi() {
  Preferences prefs;
  prefs.begin("wifi", true);
  wifiName = prefs.getString("ssid", WIFI_SSID);
  wifiPassword = prefs.getString("pass", WIFI_PASSWORD);
  prefs.end();
}

void saveWifi() {
  Preferences prefs;
  prefs.begin("wifi", false);
  prefs.putString("ssid", wifiName);
  prefs.putString("pass", wifiPassword);
  prefs.end();
}

void forgetWifi() {
  Preferences prefs;
  prefs.begin("wifi", false);
  prefs.clear();
  prefs.end();
  Serial.println("Wi-Fi забыт, перезагрузка");
  WiFi.disconnect(true, true);
  delay(300);
  ESP.restart();
}

void forgetWifiLater() {
  forgetRequested = true;
  forgetRequestTime = millis();
}

// ---------- Подключение ----------

void connectToWifi(String name, String password) {
  wifiName = name;
  wifiPassword = password;
  failReason = "";
  WiFi.begin(name.c_str(), password.c_str());
  wifiState = WIFI_CONNECTING;
  connectStartTime = millis();
  screenNeedsRedraw = true;
  Serial.print("Wi-Fi: подключаюсь к ");
  Serial.println(name);
}

void onConnected() {
  wifiState = WIFI_ONLINE;
  connectedTime = millis();
  saveWifi();

  // имя smartpot.local вместо IP-адреса
  MDNS.end();
  if (MDNS.begin("smartpot")) {
    MDNS.addService("http", "tcp", 80);
  }

  showAddress(ADDRESS_SHOW_TIME);
  logEvent("Wi-Fi: %s, %s", wifiName.c_str(), WiFi.localIP().toString().c_str());
  Serial.print("Панель: http://");
  Serial.print(WiFi.localIP());
  Serial.println("  или  http://smartpot.local");
}

void onConnectFailed() {
  if (WiFi.status() == WL_NO_SSID_AVAIL) {
    failReason = "сеть не найдена";
  } else {
    failReason = "не удалось подключиться — проверьте пароль";
  }
  Serial.print("Wi-Fi: ");
  Serial.println(failReason);

  WiFi.disconnect();
  wifiState = WIFI_SETUP;
  lastRetryTime = millis();
  startHotspot();               // снова показываем QR для настройки
  screenNeedsRedraw = true;
}

// ---------- QR-код на экране ----------

const int QR_X = 5;       // где рисовать QR и какого размера
const int QR_Y = 6;
const int QR_BOX = 160;
TFT_eSPI* qrScreen = nullptr;

// Библиотека сама вызывает эту функцию, когда QR-код готов.
void drawQrModules(esp_qrcode_handle_t qr) {
  int count = esp_qrcode_get_size(qr);         // сколько квадратиков в строке
  int cell = QR_BOX / (count + 4);             // размер одного квадратика (+ белая рамка)
  int size = cell * (count + 4);
  int x0 = QR_X + (QR_BOX - size) / 2;
  int y0 = QR_Y + (QR_BOX - size) / 2;

  qrScreen->fillRect(x0, y0, size, size, TFT_WHITE);
  for (int y = 0; y < count; y++) {
    for (int x = 0; x < count; x++) {
      if (esp_qrcode_get_module(qr, x, y)) {
        qrScreen->fillRect(x0 + (x + 2) * cell, y0 + (y + 2) * cell, cell, cell, TFT_BLACK);
      }
    }
  }
}

void drawQR(TFT_eSPI& tft, String text) {
  qrScreen = &tft;
  esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
  config.display_func = drawQrModules;
  config.max_qrcode_version = 10;
  config.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
  esp_qrcode_generate(&config, text.c_str());
}

// ---------- Экран Wi-Fi ----------
// Возвращает true, если экран занят Wi-Fi (тогда лицо не рисуем).

bool drawWifiScreen(TFT_eSPI& tft) {
  bool addressShowing = millis() - addressShowStart < addressShowDuration;
  if (wifiState == WIFI_ONLINE && !addressShowing) {
    screenNeedsRedraw = true;     // когда экран понадобится снова — нарисовать заново
    return false;
  }
  if (!screenNeedsRedraw) return true;   // уже нарисовано
  screenNeedsRedraw = false;

  uint16_t green = tft.color565(70, 200, 90);
  uint16_t grey = tft.color565(120, 120, 120);
  uint16_t orange = tft.color565(240, 170, 40);
  int cx = tft.width() / 2;

  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextPadding(0);

  if (wifiState == WIFI_SETUP) {
    // QR-код Wi-Fi: камера телефона сразу предложит подключиться к SmartPot.
    // (в имени и пароле точки доступа не должно быть символов ; , : \ ")
    drawQR(tft, "WIFI:T:WPA;S:" AP_SSID ";P:" AP_PASSWORD ";;");
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Wi-Fi setup", cx, 186, 4);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("1. Scan the QR", cx, 220, 2);
    tft.drawString("with phone camera", cx, 238, 2);
    tft.drawString("2. Pick your home", cx, 262, 2);
    tft.drawString("Wi-Fi on the page", cx, 280, 2);
    if (failReason.length() > 0) {
      tft.setTextColor(orange, TFT_BLACK);
      tft.drawString("Failed, try again", cx, 305, 2);
    } else {
      tft.setTextColor(grey, TFT_BLACK);
      tft.drawString(String(AP_SSID) + " / " + AP_PASSWORD, cx, 305, 2);
    }
  } else if (wifiState == WIFI_CONNECTING) {
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Connecting", cx, 140, 4);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(wifiName, cx, 175, 2);
  } else if (!showPanelQr) {
    // подключились: QR для приложения q.pot (имя, топик, ключ)
    drawQR(tft, appPairLink());
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Add to app", cx, 186, 4);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("q.pot app: tap +", cx, 218, 2);
    tft.drawString("then Scan QR", cx, 236, 2);
    tft.setTextColor(grey, TFT_BLACK);
    tft.drawString(WiFi.localIP().toString(), cx, 266, 2);
    tft.drawString("Tap: web panel QR", cx, 290, 2);
    tft.drawString("Hold: close", cx, 307, 2);
  } else {
    // QR с адресом веб-панели (работает только в той же сети Wi-Fi)
    drawQR(tft, "http://" + WiFi.localIP().toString());
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Web panel", cx, 186, 4);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(WiFi.localIP().toString(), cx, 220, 4);
    tft.setTextColor(grey, TFT_BLACK);
    tft.drawString("smartpot.local", cx, 248, 2);
    tft.drawString("Same Wi-Fi only", cx, 268, 2);
    tft.drawString("Tap: app QR", cx, 290, 2);
    tft.drawString("Hold: close", cx, 307, 2);
  }
  return true;
}

// ---------- begin и loop ----------

void wifiBegin() {
  WiFi.persistent(false);     // сеть храним сами (Preferences), а не во внутренней памяти Wi-Fi
  loadSavedWifi();
  if (wifiName.length() > 0) {
    WiFi.mode(WIFI_STA);
    connectToWifi(wifiName, wifiPassword);
  } else {
    startHotspot();
    wifiState = WIFI_SETUP;
  }
  WiFi.setSleep(false);       // без энергосбережения Wi-Fi: быстрее отвечает панели и MQTT
}

void wifiLoop() {
  unsigned long now = millis();

  if (hotspotOn) {
    dnsServer.processNextRequest();
  }

  if (forgetRequested && now - forgetRequestTime > 500) {
    forgetWifi();
  }

  if (wifiState == WIFI_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      onConnected();
    } else if (now - connectStartTime > CONNECT_TIMEOUT) {
      onConnectFailed();
    }
  }

  if (wifiState == WIFI_SETUP && wifiName.length() > 0) {
    // например, роутер выключали: раз в минуту пробуем сохранённую сеть,
    // но только если к горшку сейчас не подключён телефон
    if (WiFi.softAPgetStationNum() == 0 && now - lastRetryTime > RETRY_TIME) {
      lastRetryTime = now;
      WiFi.begin(wifiName.c_str(), wifiPassword.c_str());
    }
    if (WiFi.status() == WL_CONNECTED) {
      onConnected();
    }
  }

  if (wifiState == WIFI_ONLINE && hotspotOn && now - connectedTime > HOTSPOT_KEEP_TIME) {
    // страница настройки на телефоне уже успела показать адрес панели — точку доступа можно выключить
    stopHotspot();
  }
}
