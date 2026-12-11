#include "weather.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <time.h>

namespace weather {

static int tz = 300;                         
static float la = NAN, lo = NAN;
static String place;
static WeatherNow cur = {false, NAN, NAN, NAN, -1, true, 0};
static WeatherNow simW = {true, 20, NAN, NAN, 2, true, 0};
static bool simOn = false;
static volatile bool busy = false, want = true;
static uint32_t lastTry = 0, lastNtp = 0;
static bool ntpStarted = false;

static const uint32_t REFRESH_MS = 15 * 60 * 1000UL;   
static const uint32_t RETRY_MS   = 60 * 1000UL;        

static void load() {
  Preferences p; p.begin("svc", true);
  tz = p.getInt("tz", 300);
  la = p.getFloat("lat", NAN); lo = p.getFloat("lon", NAN);
  place = p.getString("city", "");
  p.end();
}

static void startNtp() {
  configTime((long)tz * 60, 0, "pool.ntp.org", "time.google.com");
  ntpStarted = true; lastNtp = millis();
}

void begin() { load(); }

bool timeOk() { return time(nullptr) > 1700000000; }
int tzMinutes() { return tz; }
void setTzMinutes(int m) {
  if (m < -720 || m > 840 || m == tz) return;
  tz = m;
  Preferences p; p.begin("svc", false); p.putInt("tz", tz); p.end();
  if (ntpStarted) startNtp();
}

bool hasPlace() { return !isnan(la) && !isnan(lo); }
const String& city() { return place; }
float lat() { return la; }
float lon() { return lo; }
const WeatherNow& now() { return simOn ? simW : cur; }
void setSim(bool on, float temp, int code, bool day) {
  simOn = on; simW.temp = temp; simW.code = code; simW.day = day; simW.at = millis();
}
bool simulated() { return simOn; }
bool available() { return simOn || hasPlace(); }
void refresh() { want = true; }

void setPlace(float lat, float lon, const String& c) {
  la = lat; lo = lon; place = c;
  Preferences p; p.begin("svc", false);
  p.putFloat("lat", la); p.putFloat("lon", lo); p.putString("city", place);
  p.end();
  cur.ok = false; want = true;
}


static String httpErr;
static bool httpGet(const String& hostPath, String& body) {
  httpErr = "";
  for (int secure = 0; secure < 2; secure++) {
    HTTPClient http;
    http.setTimeout(8000);
    WiFiClient plain; WiFiClientSecure tls;
    bool ok;
    if (secure) { tls.setInsecure(); ok = http.begin(tls, "https://" + hostPath); }
    else ok = http.begin(plain, "http://" + hostPath);
    if (!ok) { httpErr += secure ? " https:begin" : " http:begin"; continue; }
    int code = http.GET();
    if (code == 200) { body = http.getString(); http.end(); if (body.length()) return true; code = -100; }
    httpErr += String(secure ? " https:" : " http:") + code;
    http.end();
  }
  return false;
}


static float jsonNum(const String& j, const char* section, const char* key, int index = 0) {
  int s = j.indexOf(section); if (s < 0) return NAN;
  String k = String("\"") + key + "\":";
  int p = j.indexOf(k, s); if (p < 0) return NAN;
  p += k.length();
  if (j[p] == '[') {                            
    p++;
    for (int i = 0; i < index; i++) { p = j.indexOf(',', p); if (p < 0) return NAN; p++; }
  }
  return j.substring(p, p + 16).toFloat();
}

static void fetchTask(void*) {
  char path[200];
  snprintf(path, sizeof(path),
           "api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,weather_code,is_day&daily=temperature_2m_max,temperature_2m_min"
           "&timezone=auto&forecast_days=1", la, lo);
  String body;
  if (httpGet(path, body)) {
    WeatherNow w;
    w.temp = jsonNum(body, "\"current\":{", "temperature_2m");
    w.code = (int)jsonNum(body, "\"current\":{", "weather_code");
    w.day  = jsonNum(body, "\"current\":{", "is_day") > 0.5f;
    w.tmax = jsonNum(body, "\"daily\":{", "temperature_2m_max");
    w.tmin = jsonNum(body, "\"daily\":{", "temperature_2m_min");
    w.at = millis();
    w.ok = !isnan(w.temp);
    if (w.ok) cur = w;
    Serial.printf("Погода: %.1f°C, код %d\n", w.temp, w.code);
  } else Serial.println("Погода: нет ответа");
  busy = false;
  vTaskDelete(nullptr);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) return;
  uint32_t ms = millis();
  if (!ntpStarted || (!timeOk() && ms - lastNtp > 30000)) startNtp();

  if (!hasPlace() || busy) return;
  bool due = want || (cur.ok ? ms - cur.at > REFRESH_MS : ms - lastTry > RETRY_MS);
  if (!due || (lastTry && ms - lastTry < 10000)) return;
  want = false; lastTry = ms; busy = true;
  if (xTaskCreate(fetchTask, "weather", 8192, nullptr, 1, nullptr) != pdPASS) busy = false;
}


static String urlEncode(const String& s) {
  String o; char b[4];
  for (uint8_t c : s) {
    if ((c < 128 && isalnum(c)) || c == '-' || c == '_' || c == '.') o += (char)c;   
    else { snprintf(b, sizeof(b), "%%%02X", c); o += b; }
  }
  return o;
}

String geocode(const String& q) {
  String body;
  if (!httpGet("geocoding-api.open-meteo.com/v1/search?count=6&language=ru&format=json&name=" + urlEncode(q), body))
    return "null";
  httpErr = "";
  
  String out = "[";
  int p = body.indexOf("\"results\":[");
  int n = 0;
  while (p >= 0) {
    int s = body.indexOf('{', p); if (s < 0) break;
    int e = body.indexOf('}', s); if (e < 0) break;
    String o = body.substring(s, e + 1);
    auto field = [&](const char* k) -> String {
      String key = String("\"") + k + "\":";
      int i = o.indexOf(key); if (i < 0) return "";
      i += key.length();
      if (o[i] == '"') { int j = o.indexOf('"', i + 1); return o.substring(i, j + 1); }
      int j = i; while (j < (int)o.length() && o[j] != ',' && o[j] != '}') j++;
      return o.substring(i, j);
    };
    String name = field("name"), lat = field("latitude"), lon = field("longitude");
    if (name.length() && lat.length() && lon.length()) {
      if (n++) out += ',';
      String admin = field("admin1"), country = field("country");
      out += "{\"name\":" + name + ",\"lat\":" + lat + ",\"lon\":" + lon +
             ",\"admin\":" + (admin.length() ? admin : "\"\"") + ",\"country\":" + (country.length() ? country : "\"\"") + "}";
    }
    p = e + 1;                                   
    while (p < (int)body.length() && isspace((uint8_t)body[p])) p++;
    if (p >= (int)body.length() || body[p] != ',') break;
  }
  return out + "]";
}

const String& lastHttpError() { return httpErr; }

const char* codeText(int c) {
  switch (c) {
    case 0: return "Clear";
    case 1: return "Mostly clear";
    case 2: return "Partly cloudy";
    case 3: return "Overcast";
    case 45: case 48: return "Fog";
    case 51: case 53: case 55: case 56: case 57: return "Drizzle";
    case 61: case 63: case 65: case 66: case 67: return "Rain";
    case 71: case 73: case 75: case 77: return "Snow";
    case 80: case 81: case 82: return "Showers";
    case 85: case 86: return "Snow showers";
    case 95: case 96: case 99: return "Thunderstorm";
  }
  return "-";
}

}  
