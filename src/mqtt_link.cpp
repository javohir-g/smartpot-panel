#include "mqtt_link.h"
#include "config.h"

#if HAS_MQTT
#include <WiFi.h>
#include <WiFiClient.h>
#include <PubSubClient.h>
#define ARDUINOJSON_USE_LONG_LONG 1   
#include <ArduinoJson.h>
#include <Preferences.h>
#include <mbedtls/md.h>
#include <sys/time.h>
#include "secrets.h"
#include "plant.h"
#include "weather.h"
#include "web.h"

namespace mqtt_link {

static const char* const T_STATUS = MQTT_BASE_TOPIC "/status";
static const char* const T_STATE  = MQTT_BASE_TOPIC "/state";
static const char* const T_SENSOR = MQTT_BASE_TOPIC "/sensor";
static const char* const T_CMD    = MQTT_BASE_TOPIC "/cmd";
static const char* const T_HIST   = MQTT_BASE_TOPIC "/history";

static const uint32_t RETRY_MIN_MS  = 5000;    
static const uint32_t RETRY_MAX_MS  = 60000;   
static const uint32_t CHECK_MS      = 2000;    
static const uint32_t HEARTBEAT_MS  = 60000;   
static const long long CMD_MAX_AGE_MS = 120000;

static WiFiClient net;
static PubSubClient mq(net);
static bool up = false, failLogged = false;
static uint32_t lastTry = 0, retryMs = RETRY_MIN_MS, lastCheck = 0;
static uint32_t stateAt = 0, sensorAt = 0;
static String sentState, sentSensor, clientId;
static uint32_t sentHistT = 0;
static long long lastCmdTs = 0;               

bool connected() { return up; }



static void publish(const char* topic, const String& s) {
  if (!mq.publish(topic, s.c_str(), true)) Serial.printf("[mqtt] не удалось отправить в %s\n", topic);
}

static String buildState() {
  const Settings& st = plant::settings();
  JsonDocument d;
  d["mood"] = moodName(currentMood());
  d["pumping"] = plant::pumping();
  d["auto"] = st.autoWater;
  d["threshold"] = st.thresholdPct;
  d["pumpSeconds"] = st.pumpSeconds;
  d["pumpAvailable"] = plant::pumpAvailable();
  d["waterCount"] = plant::waterCount();
  int32_t ago = plant::lastWateredAgoS();
  if (ago >= 0) d["lastWateredS"] = ago / 60 * 60;   
  else d["lastWateredS"] = nullptr;
  String s; serializeJson(d, s); return s;
}

static String buildSensor() {
  const Readings& r = plant::readings();
  JsonDocument d;
  if (r.soilOk) d["soil"] = (int)lroundf(r.soilPct); else d["soil"] = nullptr;
  if (r.airOk) {
    d["temperature"] = roundf(r.tempC * 10) / 10;
    d["humidity"] = (int)lroundf(r.airHumPct);
  } else { d["temperature"] = nullptr; d["humidity"] = nullptr; }
  if (r.batOk) d["battery"] = (int)lroundf(r.batPct); else d["battery"] = nullptr;
  String s; serializeJson(d, s); return s;
}


// История датчиков (точка раз в HISTORY_STEP_S, до HISTORY_LEN точек):
// {"now":<unix-время или 0>,"step":300,"ago":[сек назад...],"soil":[...],"temp":[...],"hum":[...]}
static void addNum(String& j, float v, int dec) {
  if (isnan(v)) { j += "null"; return; }
  char b[12]; snprintf(b, sizeof(b), dec ? "%.1f" : "%.0f", v); j += b;
}

static void publishHistory(bool force) {
  int n = plant::historyCount();
  if (!n) return;
  uint32_t newest = plant::history(n - 1).t;
  if (!force && newest == sentHistT) return;
  uint32_t upS = millis() / 1000;
  String j; j.reserve(64 + n * 24);
  j += "{\"now\":"; j += weather::timeOk() ? (uint32_t)time(nullptr) : 0;
  j += ",\"step\":"; j += HISTORY_STEP_S;
  const char* keys[] = {"ago", "soil", "temp", "hum"};
  for (int k = 0; k < 4; k++) {
    j += ",\""; j += keys[k]; j += "\":[";
    for (int i = 0; i < n; i++) {
      const HistPoint& p = plant::history(i);
      if (i) j += ',';
      if (k == 0) j += upS - p.t;
      else addNum(j, k == 1 ? p.soil : k == 2 ? p.temp : p.hum, k == 2 ? 1 : 0);
    }
    j += "]";
  }
  j += "}";
  // Потоковая отправка: буфер PubSubClient маленький, а история ~7 КБ
  if (mq.beginPublish(T_HIST, j.length(), true) && mq.print(j) == j.length() && mq.endPublish()) sentHistT = newest;
  else Serial.println("[mqtt] не удалось отправить историю");
}

static void report(bool force) {
  uint32_t now = millis();
  String s = buildState();
  if (force || s != sentState || now - stateAt > HEARTBEAT_MS) { publish(T_STATE, s); sentState = s; stateAt = now; }
  s = buildSensor();
  if (force || s != sentSensor || now - sensorAt > HEARTBEAT_MS) { publish(T_SENSOR, s); sentSensor = s; sensorAt = now; }
  publishHistory(force);
}



static long long nowMs() {
  struct timeval tv; gettimeofday(&tv, nullptr);
  return (long long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static void hmacHex(const char* msg, char out[65]) {
  uint8_t mac[32];
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), (const uint8_t*)DEVICE_TOKEN,
                  strlen(DEVICE_TOKEN), (const uint8_t*)msg, strlen(msg), mac);
  for (int i = 0; i < 32; i++) snprintf(out + i * 2, 3, "%02x", mac[i]);
}


static bool sameSecret(const char* a, const char* b) {
  size_t n = strlen(a);
  if (n != strlen(b)) return false;
  uint8_t diff = 0;
  for (size_t i = 0; i < n; i++) diff |= a[i] ^ b[i];
  return diff == 0;
}

static void reject(const char* why) { Serial.printf("[mqtt] команда отклонена: %s\n", why); }

static void handleCommand(const byte* payload, unsigned int len) {
  JsonDocument d;
  if (deserializeJson(d, payload, len)) return reject("неверный JSON");
  const char* action = d["action"] | "";
  long long ts = d["ts"] | 0LL;
  const char* sig = d["sig"] | "";
  if (ts <= 0) return reject("нет ts");

  char msg[64];
  int seconds = 0; bool on = false;
  if (!strcmp(action, "water")) {
    seconds = d["seconds"] | 0;
    if (seconds < 1 || seconds > PUMP_MAX_SECONDS) return reject("seconds вне 1..PUMP_MAX_SECONDS");
    snprintf(msg, sizeof(msg), "water:%d:%lld", seconds, ts);
  } else if (!strcmp(action, "stop")) {
    snprintf(msg, sizeof(msg), "stop:%lld", ts);
  } else if (!strcmp(action, "auto")) {
    if (!d["on"].is<bool>()) return reject("для auto нужен on");
    on = d["on"];
    snprintf(msg, sizeof(msg), "auto:%d:%lld", on ? 1 : 0, ts);
  } else return reject("action: water, stop или auto");

  char expected[65];
  hmacHex(msg, expected);
  if (!sameSecret(sig, expected)) return reject("неверная подпись (проверьте DEVICE_TOKEN)");
  if (!weather::timeOk()) return reject("часы ещё не синхронизированы");
  long long skew = nowMs() - ts;
  if (skew > CMD_MAX_AGE_MS || skew < -CMD_MAX_AGE_MS) return reject("ts отличается от часов больше чем на 2 мин");
  if (ts <= lastCmdTs) return reject("уже выполнена (повтор)");
  lastCmdTs = ts;
  Preferences p; p.begin("mqtt", false); p.putULong64("ts", (uint64_t)ts); p.end();

  if (seconds) {
    const char* err = plant::waterNow(seconds);
    if (err) Serial.printf("[mqtt] полив не начат: %s\n", err);
    else plant::logEvent("Полив %d с по MQTT", seconds);
  } else if (!strcmp(action, "stop")) {
    plant::stopPump();
  } else {
    plant::settings().autoWater = on;
    plant::saveSettings();
    plant::logEvent("Автополив %s по MQTT", on ? "вкл" : "выкл");
  }
  report(false);   
}

static void onMessage(char* topic, byte* payload, unsigned int len) {
  if (!strcmp(topic, T_CMD)) handleCommand(payload, len);
}



void begin() {
  Preferences p; p.begin("mqtt", true); lastCmdTs = (long long)p.getULong64("ts", 0); p.end();
  clientId = "pot-" + WiFi.macAddress(); clientId.replace(":", "");
  mq.setServer(MQTT_HOST, MQTT_PORT);
  mq.setCallback(onMessage);
  mq.setBufferSize(512);
  mq.setKeepAlive(15);       
  mq.setSocketTimeout(3);
  Serial.printf("[mqtt] брокер %s:%d, топики %s/...\n", MQTT_HOST, MQTT_PORT, MQTT_BASE_TOPIC);
}

void loop() {
  if (!web::online()) {
    if (up) {
      
      net.stop(); up = false; failLogged = false;
      Serial.println("[mqtt] отключён: нет Wi-Fi");
    }
    return;
  }
  if (mq.connected()) {
    mq.loop();
    uint32_t now = millis();
    if (now - lastCheck >= CHECK_MS) { lastCheck = now; report(false); }
    return;
  }
  if (up) { up = false; failLogged = false; Serial.printf("[mqtt] связь потеряна (%d)\n", mq.state()); lastTry = 0; }
  if (lastTry && millis() - lastTry < retryMs) return;
  lastTry = millis();

  if (!mq.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD, T_STATUS, 1, true, "offline")) {
    if (!failLogged) { Serial.printf("[mqtt] не подключиться к %s:%d (код %d), повторяю\n", MQTT_HOST, MQTT_PORT, mq.state()); failLogged = true; }
    retryMs = min(retryMs * 2, RETRY_MAX_MS);
    return;
  }
  up = true; failLogged = false; retryMs = RETRY_MIN_MS;
  Serial.printf("[mqtt] подключён как %s\n", clientId.c_str());
  plant::logEvent("MQTT: подключён к брокеру");
  mq.subscribe(T_CMD, 1);
  mq.publish(T_STATUS, "online", true);
  report(true);
}

}  

#else
namespace mqtt_link {
void begin() {}
void loop() {}
bool connected() { return false; }
}
#endif
