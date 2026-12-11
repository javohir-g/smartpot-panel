#include "web.h"
#include "config.h"
#include "plant.h"
#include "info_panel.h"
#include "weather.h"
#include "web_page.h"     
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include <Preferences.h>
#include <qrcode.h>       

namespace web {

static WebServer server(80);
static DNSServer dns;


enum WState { W_SETUP, W_CONNECTING, W_ONLINE };
static WState wstate = W_SETUP;
static String staSsid, staPass, failReason;
static String prevSsid, prevPass, lastFail;     
static bool apOn = false;
static uint32_t connectStart = 0, apOffAt = 0, addrUntil = 0, lastRetry = 0, forgetAt = 0;
static uint32_t screenVer = 1, drawnVer = 0;

static const uint32_t CONNECT_TIMEOUT_MS = 20000;   
static const uint32_t AP_LINGER_MS       = 120000;  
static const uint32_t RETRY_MS           = 60000;   
static const uint32_t ADDRESS_SHOW_MS    = 20000;   

static void bump() { screenVer++; }

bool online() { return wstate == W_ONLINE && WiFi.status() == WL_CONNECTED; }
String address() { return "http://" + WiFi.localIP().toString(); }
void showAddress(uint32_t ms) { addrUntil = millis() + ms; bump(); }

static void startAP() {
  if (apOn) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  dns.start(53, "*", WiFi.softAPIP());          
  apOn = true; apOffAt = 0;
  Serial.printf("Настройка Wi-Fi: сеть %s, пароль %s, http://%s\n", AP_SSID, AP_PASSWORD,
                WiFi.softAPIP().toString().c_str());
}

static void stopAP() {
  if (!apOn) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
}

static void startConnect(const String& ssid, const String& pass) {
  staSsid = ssid; staPass = pass; failReason = "";
  WiFi.begin(ssid.c_str(), pass.c_str());
  wstate = W_CONNECTING; connectStart = millis(); bump();
  Serial.printf("Wi-Fi: подключаюсь к %s\n", ssid.c_str());
}

static void loadCreds() {
  Preferences p; p.begin("wifi", true);
  staSsid = p.getString("ssid", WIFI_SSID);
  staPass = p.getString("pass", WIFI_PASSWORD);
  p.end();
}

static void saveCreds() {
  Preferences p; p.begin("wifi", false);
  p.putString("ssid", staSsid); p.putString("pass", staPass);
  p.end();
}

void forgetWifi() {
  Preferences p; p.begin("wifi", false); p.clear(); p.end();
  Serial.println("Wi-Fi забыт, перезагрузка");
  WiFi.disconnect(true, true);
  delay(300);
  ESP.restart();
}

static void onConnected() {
  wstate = W_ONLINE;
  prevSsid = ""; prevPass = "";
  saveCreds();
  MDNS.end();
  if (MDNS.begin("smartpot")) MDNS.addService("http", "tcp", 80);
  if (apOn) apOffAt = millis() + AP_LINGER_MS;
  showAddress(ADDRESS_SHOW_MS);
  plant::logEvent("Wi-Fi: %s, %s", staSsid.c_str(), WiFi.localIP().toString().c_str());
  Serial.printf("Панель: %s  или  http://smartpot.local\n", address().c_str());
}


static TFT_eSPI* qrTft; static int qrX, qrY, qrBox;
static void qrDisplay(esp_qrcode_handle_t q) {
  int n = esp_qrcode_get_size(q), m = qrBox / (n + 4), size = m * (n + 4);
  int x0 = qrX + (qrBox - size) / 2, y0 = qrY + (qrBox - size) / 2;
  qrTft->fillRect(x0, y0, size, size, TFT_WHITE);              
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++)
      if (esp_qrcode_get_module(q, x, y)) qrTft->fillRect(x0 + (x + 2) * m, y0 + (y + 2) * m, m, m, TFT_BLACK);
}
static void drawQR(TFT_eSPI& tft, const String& text, int x, int y, int box) {
  qrTft = &tft; qrX = x; qrY = y; qrBox = box;
  esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
  cfg.display_func = qrDisplay;
  cfg.max_qrcode_version = 10;
  cfg.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
  esp_qrcode_generate(&cfg, text.c_str());
}

static String qrEscape(const char* s) {
  String o;
  for (; *s; s++) { if (strchr("\\;,:\"", *s)) o += '\\'; o += *s; }
  return o;
}

bool drawScreen(TFT_eSPI& tft) {
  bool want = wstate != W_ONLINE || (int32_t)(addrUntil - millis()) > 0;
  if (!want) { drawnVer = 0; return false; }
  if (drawnVer == screenVer) return true;
  drawnVer = screenVer;

  
  const uint16_t green = tft.color565(70, 200, 90), dim = tft.color565(120, 120, 120), warn = tft.color565(240, 170, 40);
  const int cx = tft.width() / 2;
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextPadding(0);

  if (wstate == W_SETUP) {
    drawQR(tft, "WIFI:T:WPA;S:" + qrEscape(AP_SSID) + ";P:" + qrEscape(AP_PASSWORD) + ";;", 5, 6, 160);
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Wi-Fi setup", cx, 186, 4);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("1. Scan the QR", cx, 220, 2);
    tft.drawString("with phone camera", cx, 238, 2);
    tft.drawString("2. Pick your home", cx, 262, 2);
    tft.drawString("Wi-Fi on the page", cx, 280, 2);
    if (failReason.length()) { tft.setTextColor(warn, TFT_BLACK); tft.drawString("Failed, try again", cx, 305, 2); }
    else { tft.setTextColor(dim, TFT_BLACK); tft.drawString(String(AP_SSID) + " / " + AP_PASSWORD, cx, 305, 2); }
  } else if (wstate == W_CONNECTING) {
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Connecting", cx, 140, 4);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(staSsid, cx, 175, 2);
  } else {
    drawQR(tft, address(), 5, 6, 160);
    tft.setTextColor(green, TFT_BLACK);
    tft.drawString("Connected!", cx, 186, 4);
    tft.setTextColor(dim, TFT_BLACK);
    tft.drawString("Panel:", cx, 218, 2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(WiFi.localIP().toString(), cx, 240, 4);
    tft.setTextColor(dim, TFT_BLACK);
    tft.drawString("smartpot.local", cx, 268, 2);
    tft.drawString("Scan QR from the", cx, 290, 2);
    tft.drawString("same Wi-Fi network", cx, 307, 2);
  }
  return true;
}


static void num(String& j, float v, int digits = 1) {
  if (isnan(v)) j += "null"; else j += String(v, digits);
}
static void str(String& j, const char* s) {
  j += '"';
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') j += '\\';
    if ((uint8_t)*s >= 0x20) j += *s;
  }
  j += '"';
}

static void sendJson(const String& j) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", j);
}

static void handleState() {
  const Readings& r = plant::readings();
  const Settings& s = plant::settings();
  uint32_t ms = millis();
  Mood m = currentMood();
  String j; j.reserve(2400);

  j += "{\"up\":"; j += ms / 1000;
  j += ",\"mood\":"; j += (int)m;
  j += ",\"demo\":"; j += demoMode() ? "true" : "false";
  j += ",\"gag\":"; j += currentGag();
  j += ",\"gagT\":"; j += gagElapsedMs();


  j += ",\"has\":{\"soil\":"; j += HAS_SOIL ? "true" : "false";
  j += ",\"air\":";   j += HAS_DHT ? "true" : "false";
  j += ",\"pump\":";  j += plant::pumpAvailable() ? "true" : "false";
  j += ",\"bat\":";   j += HAS_BATTERY ? "true" : "false";
  j += "}";

  j += ",\"soil\":"; num(j, r.soilOk ? r.soilPct : NAN);
  j += ",\"soilRaw\":"; j += r.soilOk ? r.soilRaw : -1;
  j += ",\"temp\":"; num(j, r.tempC);
  j += ",\"hum\":"; num(j, r.airHumPct, 0);
  j += ",\"err\":"; j += r.sensorError ? "true" : "false";

  j += ",\"pump\":{\"on\":"; j += plant::pumping() ? "true" : "false";
  j += ",\"left\":"; j += plant::pumpLeftMs();
  j += ",\"last\":"; j += plant::lastWateredAgoS();
  j += ",\"count\":"; j += plant::waterCount();
  j += "}";

  j += ",\"set\":{\"dry\":"; j += s.soilDryRaw;
  j += ",\"wet\":"; j += s.soilWetRaw;
  j += ",\"thr\":"; j += s.thresholdPct;
  j += ",\"sec\":"; j += s.pumpSeconds;
  j += ",\"cool\":"; j += s.cooldownMin;
  j += ",\"auto\":"; j += s.autoWater ? "true" : "false";
  j += ",\"maxSec\":"; j += PUMP_MAX_SECONDS;
  j += "}";

  j += ",\"wifi\":{\"online\":"; j += online() ? "true" : "false";
  j += ",\"ssid\":"; str(j, staSsid.c_str());
  j += ",\"ip\":"; str(j, WiFi.localIP().toString().c_str());
  j += ",\"rssi\":"; j += online() ? WiFi.RSSI() : 0;
  j += ",\"fail\":"; str(j, lastFail.c_str());
  j += "}";
  j += ",\"bat\":"; if (r.batOk) { j += "{\"pct\":"; num(j, r.batPct, 0); j += ",\"v\":"; num(j, r.batV, 2); j += "}"; } else j += "null";
  j += ",\"heap\":"; j += ESP.getFreeHeap();

  j += ",\"screen\":{\"page\":"; j += info::page();
  j += ",\"rot\":"; j += info::rotate();
  j += ",\"mask\":"; j += info::pageMask();
  j += ",\"city\":"; str(j, weather::city().c_str());
  j += "}";

  const WeatherNow& real = weather::simulated() ? WeatherNow{false} : weather::now();
  j += ",\"weather\":{\"city\":"; str(j, weather::city().c_str());
  j += ",\"lat\":"; num(j, weather::lat(), 3);
  j += ",\"lon\":"; num(j, weather::lon(), 3);
  j += ",\"ok\":"; j += real.ok ? "true" : "false";
  j += ",\"temp\":"; num(j, real.ok ? real.temp : NAN);
  j += ",\"code\":"; j += real.ok ? real.code : -1;
  j += ",\"ago\":"; j += real.ok ? (millis() - real.at) / 1000 : -1;
  j += ",\"tz\":"; j += weather::tzMinutes();
  j += ",\"time\":"; j += weather::timeOk() ? (uint32_t)time(nullptr) : 0;
  j += "}";

  const SimValues& sv = plant::sim();
  const WeatherNow& wn = weather::now();
  j += ",\"sim\":{\"on\":"; j += sv.on ? "true" : "false";
  j += ",\"soil\":"; num(j, sv.soil, 0);
  j += ",\"temp\":"; num(j, sv.temp);
  j += ",\"hum\":"; num(j, sv.hum, 0);
  j += ",\"bat\":"; num(j, sv.bat, 0);
  j += ",\"w\":"; j += weather::simulated() ? "true" : "false";
  j += ",\"wt\":"; num(j, weather::simulated() ? wn.temp : NAN, 0);
  j += ",\"wc\":"; j += weather::simulated() ? wn.code : -1;
  j += ",\"wd\":"; j += (!weather::simulated() || wn.day) ? "true" : "false";
  j += "}";

  j += ",\"events\":[";
  for (int i = 0; i < plant::eventCount(); i++) {
    const PlantEvent& e = plant::event(i);
    if (i) j += ',';
    j += '['; j += e.t; j += ','; str(j, e.text); j += ']';
  }
  j += "]}";
  sendJson(j);
}

static void handleHistory() {
  int n = plant::historyCount();
  String j; j.reserve(64 + n * 40);
  j += "{\"now\":"; j += millis() / 1000;
  j += ",\"step\":"; j += HISTORY_STEP_S;
  const char* keys[] = {"t", "soil", "temp", "hum"};
  for (int k = 0; k < 4; k++) {
    j += ",\""; j += keys[k]; j += "\":[";
    for (int i = 0; i < n; i++) {
      const HistPoint& p = plant::history(i);
      if (i) j += ',';
      switch (k) {
        case 0: j += p.t; break;
        case 1: num(j, p.soil); break;
        case 2: num(j, p.temp); break;
        case 3: num(j, p.hum, 0); break;
      }
    }
    j += "]";
  }
  j += "}";
  sendJson(j);
}

static void reply(const char* err) {
  if (err) { String j = "{\"ok\":false,\"error\":"; str(j, err); j += "}"; server.send(400, "application/json; charset=utf-8", j); }
  else sendJson("{\"ok\":true}");
}

static void handleWater() {
  uint8_t sec = server.hasArg("s") ? server.arg("s").toInt() : plant::settings().pumpSeconds;
  reply(plant::waterNow(sec));
}

static void handleStop() { plant::stopPump(); reply(nullptr); }

static void handleSettings() {
  Settings& s = plant::settings();
  if (server.hasArg("thr"))  s.thresholdPct = server.arg("thr").toInt();
  if (server.hasArg("sec"))  s.pumpSeconds  = server.arg("sec").toInt();
  if (server.hasArg("cool")) s.cooldownMin  = server.arg("cool").toInt();
  if (server.hasArg("dry"))  s.soilDryRaw   = server.arg("dry").toInt();
  if (server.hasArg("wet"))  s.soilWetRaw   = server.arg("wet").toInt();
  if (server.hasArg("auto")) s.autoWater    = server.arg("auto") == "1";
  plant::saveSettings();
  plant::logEvent("Настройки сохранены");
  reply(nullptr);
}

static void handleCalibrate() {
  bool dry = server.arg("which") != "wet";
  reply(plant::calibrate(dry) ? nullptr : "датчик почвы не подключён (HAS_SOIL 0 в config.h)");
}


static void handleScreen() {
  if (server.hasArg("mask")) info::setMask(server.arg("mask").toInt());
  if (server.hasArg("rot"))  info::setRotate(server.arg("rot").toInt());
  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p < 0 || p >= info::P_COUNT) return reply("нет такой страницы");
    info::setPage(p);
  }
  reply(nullptr);
}


static float argF(const char* k, float def) {
  if (!server.hasArg(k)) return def;
  String v = server.arg(k); v.trim();
  return v.length() ? v.toFloat() : NAN;
}
static void handleSim() {
  SimValues v = plant::sim();
  if (server.hasArg("on")) v.on = server.arg("on") == "1";
  v.soil = argF("soil", v.soil); if (!isnan(v.soil)) v.soil = constrain(v.soil, 0.f, 100.f);
  v.temp = argF("temp", v.temp);
  v.hum  = argF("hum", v.hum);   if (!isnan(v.hum)) v.hum = constrain(v.hum, 0.f, 100.f);
  v.bat  = argF("bat", v.bat);   if (!isnan(v.bat)) v.bat = constrain(v.bat, 0.f, 100.f);
  plant::setSim(v);

  const WeatherNow& w = weather::now();
  bool wOn = server.hasArg("w") ? server.arg("w") == "1" : weather::simulated();
  float wt = argF("wt", weather::simulated() ? w.temp : 20);
  int wc = server.hasArg("wc") ? server.arg("wc").toInt() : (weather::simulated() ? w.code : 2);
  bool wd = server.hasArg("wd") ? server.arg("wd") == "1" : (weather::simulated() ? w.day : true);
  weather::setSim(wOn, isnan(wt) ? 20 : wt, wc, wd);
  reply(nullptr);
}


static void handleGeocode() {
  String q = server.arg("q"); q.trim();
  if (q.length() < 2) return reply("введите название города");
  if (!online()) return reply("горшок не в сети");
  String list = weather::geocode(q);
  if (list == "null") return reply((String("сервис поиска не ответил (") + weather::lastHttpError() + " ), попробуйте ещё раз").c_str());
  sendJson("{\"ok\":true,\"list\":" + list + "}");
}
static void handlePlace() {
  if (server.arg("clear") == "1") { weather::setPlace(NAN, NAN, ""); plant::logEvent("Город для погоды убран"); return reply(nullptr); }
  float la = server.arg("lat").toFloat(), lo = server.arg("lon").toFloat();
  String c = server.arg("city"); c.trim();
  if (!server.hasArg("lat") || !server.hasArg("lon") || la < -90 || la > 90 || lo < -180 || lo > 180) return reply("неверные координаты");
  if (c.length() > 60) c = c.substring(0, 60);
  weather::setPlace(la, lo, c);
  plant::logEvent("Погода: %s", c.c_str());
  reply(nullptr);
}
static void handleTz() {
  if (!server.hasArg("tz")) return reply("нет часового пояса");
  int tz = server.arg("tz").toInt();
  if (tz < -720 || tz > 840) return reply("неверный часовой пояс");
  weather::setTzMinutes(tz);
  reply(nullptr);
}

static void handleGag() {
  int g = server.arg("g").toInt();
  if (g < 0 || g >= gagCount()) return reply("нет такой анимации");
  playGag(g);
  reply(nullptr);
}

static void handleMood() {
  int m = server.arg("m").toInt();
  if (m < 0 || m >= MOOD_COUNT) return reply("нет такой эмоции");
  showMoodFor((Mood)m, 30000);
  reply(nullptr);
}



static String scanCache = "[]";
static void handleScan() {
  int n = WiFi.scanComplete();
  bool busy = false;
  if (n == WIFI_SCAN_FAILED || server.hasArg("refresh")) { WiFi.scanNetworks(true); busy = true; }
  else if (n == WIFI_SCAN_RUNNING) busy = true;
  else if (n >= 0) {
    String j = "[";
    int added = 0;
    for (int i = 0; i < n; i++) {
      String ss = WiFi.SSID(i);
      if (!ss.length()) continue;
      bool dup = false;
      for (int k = 0; k < i; k++) if (WiFi.SSID(k) == ss) { dup = true; break; }
      if (dup) continue;
      if (added++) j += ',';
      j += "{\"ssid\":"; str(j, ss.c_str());
      j += ",\"rssi\":"; j += WiFi.RSSI(i);
      j += ",\"open\":"; j += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false";
      j += "}";
    }
    j += "]";
    scanCache = j;
    WiFi.scanDelete();
  }
  sendJson(String("{\"busy\":") + (busy ? "true" : "false") + ",\"list\":" + scanCache + "}");
}

static void handleWifiSet() {
  String ss = server.arg("ssid");
  if (!ss.length()) return reply("не выбрана сеть");
  if (wstate == W_ONLINE) { prevSsid = staSsid; prevPass = staPass; }
  lastFail = "";
  reply(nullptr);
  delay(100);                                     
  startConnect(ss, server.arg("pass"));
}

static void handleWifiState() {
  String j = "{\"state\":\"";
  j += wstate == W_ONLINE ? "online" : wstate == W_CONNECTING ? "connecting" : "setup";
  j += "\",\"ssid\":"; str(j, staSsid.c_str());
  j += ",\"ip\":"; str(j, WiFi.localIP().toString().c_str());
  j += ",\"fail\":"; str(j, failReason.c_str());
  j += "}";
  sendJson(j);
}

static void handleForget() { reply(nullptr); forgetAt = millis() + 500; }

static bool viaAP() { return apOn && server.client().localIP() == WiFi.softAPIP(); }

static void sendPage(const char* html) {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", html);
}

void begin() {
  WiFi.persistent(false);
  loadCreds();
  if (staSsid.length()) { WiFi.mode(WIFI_STA); startConnect(staSsid, staPass); }
  else { startAP(); wstate = W_SETUP; }
  WiFi.setSleep(false);

  
  server.on("/", HTTP_GET, [] { sendPage(viaAP() && wstate != W_ONLINE ? SETUP_HTML : PANEL_HTML); });
  server.on("/panel", HTTP_GET, [] { sendPage(PANEL_HTML); });
  server.on("/setup", HTTP_GET, [] { sendPage(SETUP_HTML); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/water", HTTP_POST, handleWater);
  server.on("/api/stop", HTTP_POST, handleStop);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/calibrate", HTTP_POST, handleCalibrate);
  server.on("/api/mood", HTTP_POST, handleMood);
  server.on("/api/gag", HTTP_POST, handleGag);
  server.on("/api/screen", HTTP_POST, handleScreen);
  server.on("/api/sim", HTTP_POST, handleSim);
  server.on("/api/geocode", HTTP_GET, handleGeocode);
  server.on("/api/place", HTTP_POST, handlePlace);
  server.on("/api/tz", HTTP_POST, handleTz);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/wifi", HTTP_GET, handleWifiState);
  server.on("/api/wifi", HTTP_POST, handleWifiSet);
  server.on("/api/wifi/forget", HTTP_POST, handleForget);
  server.onNotFound([] {
    
    if (apOn) {
      server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
      server.send(302, "text/plain", "");
    } else server.send(404, "text/plain", "not found");
  });
  server.begin();
}

void loop() {
  if (apOn) dns.processNextRequest();
  server.handleClient();
  uint32_t now = millis();

  if (forgetAt && (int32_t)(now - forgetAt) > 0) forgetWifi();

  switch (wstate) {
    case W_CONNECTING:
      if (WiFi.status() == WL_CONNECTED) onConnected();
      else if (now - connectStart > CONNECT_TIMEOUT_MS) {
        failReason = WiFi.status() == WL_NO_SSID_AVAIL ? "сеть не найдена" : "не удалось подключиться — проверьте пароль";
        Serial.printf("Wi-Fi: %s\n", failReason.c_str());
        if (prevSsid.length()) {                       
          lastFail = "«" + staSsid + "»: " + failReason;
          plant::logEvent("Wi-Fi: не вышло, назад к %s", prevSsid.c_str());
          String s = prevSsid, p = prevPass; prevSsid = "";
          startConnect(s, p);
          break;
        }
        WiFi.disconnect();
        wstate = W_SETUP; lastRetry = now;
        startAP(); bump();
      }
      break;
    case W_SETUP:
      
      
      if (staSsid.length() && WiFi.softAPgetStationNum() == 0 && now - lastRetry > RETRY_MS) {
        lastRetry = now; WiFi.begin(staSsid.c_str(), staPass.c_str());
      }
      if (staSsid.length() && WiFi.status() == WL_CONNECTED) onConnected();
      break;
    case W_ONLINE:
      if (apOn && apOffAt && (int32_t)(now - apOffAt) > 0) stopAP();
      break;
  }
}

}  
