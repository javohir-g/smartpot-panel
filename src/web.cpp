// Веб-сервер горшка: локальная панель и её API.
//
// Браузер в домашней сети открывает http://<адрес горшка>/ и получает страницу панели.
// Страница каждые несколько секунд спрашивает /api/state, а кнопки отправляют POST-запросы:
//   GET  /api/state     — все данные горшка (JSON)
//   GET  /api/history   — история за 24 часа
//   POST /api/water     — полить (s = секунды)
//   POST /api/stop      — остановить насос
//   POST /api/settings  — порог, время полива, пауза, калибровка, автополив
//   POST /api/calibrate — запомнить «сухо» или «мокро»
//   POST /api/screen    — страница экрана, листание
//   GET  /api/geocode, POST /api/place, POST /api/tz — город и часовой пояс для погоды
//   GET  /api/scan, GET/POST /api/wifi, POST /api/wifi/forget — настройка Wi-Fi

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "web.h"
#include "wifi_setup.h"
#include "config.h"
#include "plant.h"
#include "info_panel.h"
#include "weather.h"
#include "web_page.h"     // HTML страниц (собирается из папки web/)

WebServer server(80);
String wifiScanResult = "[]";    // последний список найденных сетей

// ---------- Помощники для ответа ----------

void sendJson(JsonDocument& doc) {
  String json;
  serializeJson(doc, json);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void sendOk() {
  JsonDocument doc;
  doc["ok"] = true;
  sendJson(doc);
}

void sendError(String message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = message;
  String json;
  serializeJson(doc, json);
  server.send(400, "application/json; charset=utf-8", json);
}

void sendPage(const char* html) {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", html);
}

// Записать число с нужным количеством знаков после запятой (или null, если значения нет).
void setNumber(JsonVariant field, float value, int decimals) {
  if (isnan(value)) {
    field.set(nullptr);
  } else {
    float scale = pow(10, decimals);
    field.set(round(value * scale) / scale);
  }
}

void addNumber(JsonArray list, float value, int decimals) {
  setNumber(list.add<JsonVariant>(), value, decimals);
}

// ---------- GET /api/state ----------

void handleState() {
  const Readings& r = plantReadings();
  const Settings& s = plantSettings();
  JsonDocument doc;

  doc["up"] = millis() / 1000;            // сколько секунд работает горшок
  doc["mood"] = (int)currentMood();
  doc["gag"] = currentGag();              // какая сценка идёт (чтобы лицо в панели совпадало)
  doc["gagT"] = gagElapsedMs();

  // какие датчики подключены
  doc["has"]["soil"] = HAS_SOIL == 1;
  doc["has"]["air"] = HAS_DHT == 1;
  doc["has"]["pump"] = pumpAvailable();

  // показания
  if (r.soilOk) {
    setNumber(doc["soil"], r.soilPct, 1);
  } else {
    doc["soil"] = nullptr;
  }
  setNumber(doc["temp"], r.tempC, 1);
  setNumber(doc["hum"], r.airHumPct, 0);

  // насос
  doc["pump"]["on"] = isPumping();
  doc["pump"]["left"] = pumpLeftMs();
  doc["pump"]["last"] = lastWateredAgoS();
  doc["pump"]["count"] = waterCount();

  // настройки
  doc["set"]["dry"] = s.soilDryRaw;
  doc["set"]["wet"] = s.soilWetRaw;
  doc["set"]["thr"] = s.thresholdPct;
  doc["set"]["sec"] = s.pumpSeconds;
  doc["set"]["cool"] = s.cooldownMin;
  doc["set"]["auto"] = s.autoWater;
  doc["set"]["maxSec"] = PUMP_MAX_SECONDS;

  // Wi-Fi
  doc["wifi"]["online"] = wifiOnline();
  doc["wifi"]["ssid"] = currentWifiName();
  doc["wifi"]["ip"] = WiFi.localIP().toString();
  if (wifiOnline()) {
    doc["wifi"]["rssi"] = WiFi.RSSI();     // сила сигнала, дБм
  } else {
    doc["wifi"]["rssi"] = 0;
  }

  // аккумулятор
  if (r.batOk) {
    setNumber(doc["bat"]["pct"], r.batPct, 0);
    setNumber(doc["bat"]["v"], r.batV, 2);
  } else {
    doc["bat"] = nullptr;
  }

  doc["heap"] = ESP.getFreeHeap();          // свободная память

  // экран горшка
  doc["screen"]["page"] = currentPage();
  doc["screen"]["rot"] = pageRotate();
  doc["screen"]["mask"] = pageMask();

  // погода и время
  const WeatherNow& w = currentWeather();
  doc["weather"]["city"] = weatherCity();
  setNumber(doc["weather"]["lat"], weatherLat(), 3);
  setNumber(doc["weather"]["lon"], weatherLon(), 3);
  doc["weather"]["ok"] = w.ok;
  if (w.ok) {
    setNumber(doc["weather"]["temp"], w.temp, 1);
    doc["weather"]["code"] = w.code;
    doc["weather"]["ago"] = (millis() - w.at) / 1000;
  } else {
    doc["weather"]["temp"] = nullptr;
    doc["weather"]["code"] = -1;
    doc["weather"]["ago"] = -1;
  }
  doc["weather"]["tz"] = timezoneMinutes();
  if (timeOk()) {
    doc["weather"]["time"] = (uint32_t)time(nullptr);
  } else {
    doc["weather"]["time"] = 0;
  }

  // журнал событий: [[секунды, текст], ...]
  JsonArray events = doc["events"].to<JsonArray>();
  for (int i = 0; i < eventCount(); i++) {
    const PlantEvent& e = eventAt(i);
    JsonArray item = events.add<JsonArray>();
    item.add(e.t);
    item.add(e.text);
  }

  sendJson(doc);
}

// ---------- GET /api/history ----------
// {"now":..., "step":300, "t":[...], "soil":[...], "temp":[...], "hum":[...]}

void handleHistory() {
  JsonDocument doc;
  doc["now"] = millis() / 1000;
  doc["step"] = HISTORY_STEP_S;

  JsonArray times = doc["t"].to<JsonArray>();
  JsonArray soil = doc["soil"].to<JsonArray>();
  JsonArray temp = doc["temp"].to<JsonArray>();
  JsonArray hum = doc["hum"].to<JsonArray>();

  for (int i = 0; i < historyCount(); i++) {
    const HistPoint& p = historyPoint(i);
    times.add(p.t);
    addNumber(soil, p.soil, 1);
    addNumber(temp, p.temp, 1);
    addNumber(hum, p.hum, 0);
  }

  sendJson(doc);
}

// ---------- Полив и настройки ----------

void handleWater() {
  int seconds = plantSettings().pumpSeconds;
  if (server.hasArg("s")) {
    seconds = server.arg("s").toInt();
  }
  const char* error = waterNow(seconds);    // nullptr — значит всё хорошо
  if (error) {
    sendError(error);
  } else {
    sendOk();
  }
}

void handleStop() {
  stopPump();
  sendOk();
}

void handleSettings() {
  Settings& s = plantSettings();
  if (server.hasArg("thr"))  s.thresholdPct = server.arg("thr").toInt();
  if (server.hasArg("sec"))  s.pumpSeconds  = server.arg("sec").toInt();
  if (server.hasArg("cool")) s.cooldownMin  = server.arg("cool").toInt();
  if (server.hasArg("dry"))  s.soilDryRaw   = server.arg("dry").toInt();
  if (server.hasArg("wet"))  s.soilWetRaw   = server.arg("wet").toInt();
  if (server.hasArg("auto")) s.autoWater    = server.arg("auto") == "1";
  saveSettings();
  logEvent("Настройки сохранены");
  sendOk();
}

void handleCalibrate() {
  bool dry = server.arg("which") != "wet";
  if (calibrateSoil(dry)) {
    sendOk();
  } else {
    sendError("датчик почвы не подключён (HAS_SOIL 0 в config.h)");
  }
}

// ---------- Экран горшка ----------

void handleScreen() {
  if (server.hasArg("mask")) setPageMask(server.arg("mask").toInt());
  if (server.hasArg("rot"))  setPageRotate(server.arg("rot").toInt());
  if (server.hasArg("page")) {
    int page = server.arg("page").toInt();
    if (page < 0 || page >= P_COUNT) {
      sendError("нет такой страницы");
      return;
    }
    setPage(page);
  }
  sendOk();
}

// ---------- Погода: город и часовой пояс ----------

void handleGeocode() {
  String query = server.arg("q");
  query.trim();
  if (query.length() < 2) {
    sendError("введите название города");
    return;
  }
  if (!wifiOnline()) {
    sendError("горшок не в сети");
    return;
  }
  String list = geocode(query);     // список городов в виде JSON от сервиса Open-Meteo
  if (list == "null") {
    sendError("сервис поиска не ответил (" + weatherHttpError() + "), попробуйте ещё раз");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["list"] = serialized(list);   // вставляем готовый JSON как есть
  sendJson(doc);
}

void handlePlace() {
  if (server.arg("clear") == "1") {
    setWeatherPlace(NAN, NAN, "");
    logEvent("Город для погоды убран");
    sendOk();
    return;
  }
  if (!server.hasArg("lat") || !server.hasArg("lon")) {
    sendError("неверные координаты");
    return;
  }
  float lat = server.arg("lat").toFloat();
  float lon = server.arg("lon").toFloat();
  if (lat < -90 || lat > 90 || lon < -180 || lon > 180) {
    sendError("неверные координаты");
    return;
  }
  String city = server.arg("city");
  city.trim();
  city = city.substring(0, 60);
  setWeatherPlace(lat, lon, city);
  logEvent("Погода: %s", city.c_str());
  sendOk();
}

void handleTimezone() {
  if (!server.hasArg("tz")) {
    sendError("нет часового пояса");
    return;
  }
  int minutes = server.arg("tz").toInt();
  if (minutes < -720 || minutes > 840) {
    sendError("неверный часовой пояс");
    return;
  }
  setTimezoneMinutes(minutes);
  sendOk();
}

// ---------- Wi-Fi ----------

// Список сетей вокруг. Поиск идёт в фоне: первый запрос его запускает,
// следующие получают результат. busy = true — поиск ещё идёт.
void handleScan() {
  int found = WiFi.scanComplete();
  bool busy = false;

  if (found == WIFI_SCAN_FAILED || server.hasArg("refresh")) {
    WiFi.scanNetworks(true);       // true = искать в фоне
    busy = true;
  } else if (found == WIFI_SCAN_RUNNING) {
    busy = true;
  } else if (found >= 0) {
    JsonDocument list;
    JsonArray networks = list.to<JsonArray>();
    for (int i = 0; i < found; i++) {
      String name = WiFi.SSID(i);
      if (name.length() == 0) continue;          // скрытая сеть

      bool duplicate = false;                    // одна сеть может прийти несколько раз
      for (int k = 0; k < i; k++) {
        if (WiFi.SSID(k) == name) duplicate = true;
      }
      if (duplicate) continue;

      JsonObject net = networks.add<JsonObject>();
      net["ssid"] = name;
      net["rssi"] = WiFi.RSSI(i);
      net["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    }
    wifiScanResult = "";
    serializeJson(list, wifiScanResult);
    WiFi.scanDelete();
  }

  JsonDocument doc;
  doc["busy"] = busy;
  doc["list"] = serialized(wifiScanResult);
  sendJson(doc);
}

void handleWifiState() {
  JsonDocument doc;
  doc["state"] = wifiStateText();
  doc["ssid"] = currentWifiName();
  doc["ip"] = WiFi.localIP().toString();
  doc["fail"] = wifiFailReason();
  sendJson(doc);
}

void handleWifiSet() {
  String name = server.arg("ssid");
  if (name.length() == 0) {
    sendError("не выбрана сеть");
    return;
  }
  sendOk();          // сначала отвечаем браузеру,
  delay(100);
  connectToWifi(name, server.arg("pass"));   // потом переподключаемся
}

void handleForget() {
  sendOk();
  forgetWifiLater();
}

// ---------- Страницы ----------

void handleRoot() {
  // телефон подключён к точке доступа SmartPot и сеть ещё не настроена — показываем настройку
  bool fromHotspot = hotspotActive() && server.client().localIP() == WiFi.softAPIP();
  if (fromHotspot && !wifiOnline()) {
    sendPage(SETUP_HTML);
  } else {
    sendPage(PANEL_HTML);
  }
}

void handlePanel() {
  sendPage(PANEL_HTML);
}

void handleSetup() {
  sendPage(SETUP_HTML);
}

void handleNotFound() {
  if (hotspotActive()) {
    // любой адрес на точке доступа ведём на страницу настройки
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(404, "text/plain", "not found");
  }
}

// ---------- begin и loop ----------

void webBegin() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/panel", HTTP_GET, handlePanel);
  server.on("/setup", HTTP_GET, handleSetup);

  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/water", HTTP_POST, handleWater);
  server.on("/api/stop", HTTP_POST, handleStop);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/calibrate", HTTP_POST, handleCalibrate);
  server.on("/api/screen", HTTP_POST, handleScreen);
  server.on("/api/geocode", HTTP_GET, handleGeocode);
  server.on("/api/place", HTTP_POST, handlePlace);
  server.on("/api/tz", HTTP_POST, handleTimezone);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/wifi", HTTP_GET, handleWifiState);
  server.on("/api/wifi", HTTP_POST, handleWifiSet);
  server.on("/api/wifi/forget", HTTP_POST, handleForget);
  server.onNotFound(handleNotFound);

  server.begin();
}

void webLoop() {
  server.handleClient();
}
