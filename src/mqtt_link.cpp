// Связь горшка с интернетом через MQTT.
//
// Горшок подключается к брокеру и:
//   - отправляет (publish) свои данные в топики status, state, sensor, history;
//   - слушает (subscribe) топик cmd и выполняет команды: полить, остановить, автополив.
// Каждая команда подписана секретным ключом DEVICE_TOKEN (HMAC-SHA256),
// поэтому чужие команды горшок не выполнит.

#include <WiFi.h>
#include <PubSubClient.h>
#define ARDUINOJSON_USE_LONG_LONG 1
#include <ArduinoJson.h>
#include <Preferences.h>
#include "mqtt_link.h"
#include "config.h"
#include "secrets.h"
#include "plant.h"
#include "weather.h"
#include "web.h"
#include "wifi_setup.h"
#include "security.h"
#include "info_panel.h"

// ---------- Топики ----------
const char* TOPIC_STATUS  = MQTT_BASE_TOPIC "/status";    // online / offline
const char* TOPIC_STATE   = MQTT_BASE_TOPIC "/state";     // эмоция, насос, настройки
const char* TOPIC_SENSOR  = MQTT_BASE_TOPIC "/sensor";    // почва, температура, влажность
const char* TOPIC_HISTORY = MQTT_BASE_TOPIC "/history";   // история за 24 часа
const char* TOPIC_CMD     = MQTT_BASE_TOPIC "/cmd";       // команды от панели

// ---------- Настройки времени ----------
const unsigned long RECONNECT_TIME = 10000;      // повторить подключение через 10 с
const unsigned long SEND_INTERVAL  = 5000;       // отправлять данные каждые 5 с
const unsigned long FACE_SHOW_MS   = 15000;      // сколько держать эмоцию, выбранную в приложении
const long long     MAX_CMD_AGE    = 120000;     // команда старше 2 минут не принимается

// ---------- Переменные ----------
WiFiClient espClient;
PubSubClient mqtt_client(espClient);
String mqttClientId;

bool mqttWasConnected = false;
unsigned long lastConnectTry = 0;
unsigned long lastSendTime = 0;
uint32_t lastHistorySent = 0;   // время последней точки истории, которую уже отправили

long long lastCommandTime = 0;   // время последней выполненной команды (защита от повтора)

// ---------- Отправка одного сообщения ----------

// retained = true: брокер запоминает последнее сообщение и сразу отдаёт его новой панели.
void publishMessage(const char* topic, String message) {
  if (mqtt_client.publish(topic, message.c_str(), true)) {
    Serial.print("[MQTT] Published to ");
    Serial.print(topic);
    Serial.print(": ");
    Serial.println(message);
  } else {
    Serial.print("[MQTT] Failed to publish to ");
    Serial.println(topic);
  }
}

// ---------- Подготовка JSON с данными ----------

// {"mood":"HAPPY","pumping":false,"auto":true,"threshold":35,"pumpSeconds":4,"pumpAvailable":true,"timestamp":1797000000}
String makeStateJson() {
  Settings& settings = plantSettings();
  JsonDocument doc;
  doc["mood"] = moodName(currentMood());
  doc["pumping"] = isPumping();
  doc["auto"] = settings.autoWater;
  doc["threshold"] = settings.thresholdPct;
  doc["pumpSeconds"] = settings.pumpSeconds;
  doc["pumpAvailable"] = pumpAvailable();
  doc["page"] = currentPage();          // какой виджет сейчас на экране
  doc["timestamp"] = time(nullptr);     // секунды с 1970 года (время из NTP)

  String json;
  serializeJson(doc, json);
  return json;
}

// {"soil":58,"temperature":24.6,"humidity":52,"timestamp":1797000000}
// Если датчик не работает — вместо числа null.
String makeSensorJson() {
  const Readings& r = plantReadings();
  JsonDocument doc;

  if (r.soilOk) {
    doc["soil"] = round(r.soilPct);
  } else {
    doc["soil"] = nullptr;
  }

  if (r.airOk) {
    doc["temperature"] = round(r.tempC * 10) / 10;   // одна цифра после запятой
    doc["humidity"] = round(r.airHumPct);
  } else {
    doc["temperature"] = nullptr;
    doc["humidity"] = nullptr;
  }

  doc["timestamp"] = time(nullptr);

  String json;
  serializeJson(doc, json);
  return json;
}

// Добавить число в массив JSON (или null, если значения нет).
void addValue(JsonArray list, float value, int decimals) {
  if (isnan(value)) {
    list.add(nullptr);
  } else if (decimals == 1) {
    list.add(round(value * 10) / 10);
  } else {
    list.add(round(value));
  }
}

// История: {"now":..., "step":300, "ago":[...], "soil":[...], "temp":[...], "hum":[...]}
// ago — сколько секунд назад снята каждая точка.
void sendHistory(bool force) {
  int count = historyCount();
  if (count == 0) return;

  // новых точек не появилось — повторно не отправляем
  uint32_t newest = historyPoint(count - 1).t;
  if (!force && newest == lastHistorySent) return;

  JsonDocument doc;
  if (timeOk()) {
    doc["now"] = (uint32_t)time(nullptr);
  } else {
    doc["now"] = 0;
  }
  doc["step"] = HISTORY_STEP_S;

  JsonArray ago  = doc["ago"].to<JsonArray>();
  JsonArray soil = doc["soil"].to<JsonArray>();
  JsonArray temp = doc["temp"].to<JsonArray>();
  JsonArray hum  = doc["hum"].to<JsonArray>();

  uint32_t uptime = millis() / 1000;
  for (int i = 0; i < count; i++) {
    const HistPoint& p = historyPoint(i);
    ago.add(uptime - p.t);
    addValue(soil, p.soil, 0);
    addValue(temp, p.temp, 1);
    addValue(hum, p.hum, 0);
  }

  String json;
  serializeJson(doc, json);
  // историю (несколько КБ) целиком не печатаем — только сколько точек
  if (mqtt_client.publish(TOPIC_HISTORY, json.c_str(), true)) {
    lastHistorySent = newest;
    Serial.print("[MQTT] Published to ");
    Serial.print(TOPIC_HISTORY);
    Serial.print(": ");
    Serial.print(count);
    Serial.println(" points");
  } else {
    Serial.print("[MQTT] Failed to publish to ");
    Serial.println(TOPIC_HISTORY);
  }
}

// ---------- Отправка данных ----------

// Состояние и датчики отправляем всегда, историю — только если появилась новая точка.
void sendData() {
  publishMessage(TOPIC_STATE, makeStateJson());
  publishMessage(TOPIC_SENSOR, makeSensorJson());
  sendHistory(false);
}

void rejectCommand(const char* reason) {
  Serial.print("[MQTT] команда отклонена: ");
  Serial.println(reason);
}

// ---------- Выполнение команды ----------
// Примеры команд:
//   {"action":"water","seconds":4,"ts":1797000000000,"sig":"..."}
//   {"action":"stop","ts":...,"sig":"..."}
//   {"action":"auto","on":true,"ts":...,"sig":"..."}

void handleCommand(byte* payload, unsigned int length) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) {
    rejectCommand("неверный JSON");
    return;
  }

  String action = doc["action"].as<String>();
  long long ts = doc["ts"].as<long long>();          // время отправки, мс с 1970 года
  String signature = doc["sig"].as<String>();
  int seconds = 0;
  bool autoOn = false;
  int faceMood = -1;
  int page = -1;

  if (ts <= 0) {
    rejectCommand("нет времени ts");
    return;
  }

  // 1. Собираем текст, который должна была подписать панель
  char text[64];
  if (action == "water") {
    seconds = doc["seconds"].as<int>();
    if (seconds < 1 || seconds > PUMP_MAX_SECONDS) {
      rejectCommand("неверное число секунд");
      return;
    }
    sprintf(text, "water:%d:%lld", seconds, ts);
  } else if (action == "stop") {
    sprintf(text, "stop:%lld", ts);
  } else if (action == "auto") {
    if (!doc["on"].is<bool>()) {
      rejectCommand("для auto нужен on");
      return;
    }
    autoOn = doc["on"];
    sprintf(text, "auto:%d:%lld", autoOn, ts);
  } else if (action == "face") {
    // показать эмоцию по имени, например HAPPY
    String name = doc["mood"].as<String>();
    for (int i = 0; i < MOOD_COUNT; i++) {
      if (name == moodName((Mood)i)) faceMood = i;
    }
    if (faceMood < 0) {
      rejectCommand("нет такой эмоции");
      return;
    }
    snprintf(text, sizeof(text), "face:%s:%lld", moodName((Mood)faceMood), ts);
  } else if (action == "page") {
    // переключить виджет (страницу) на экране
    if (!doc["page"].is<int>()) {
      rejectCommand("для page нужен номер");
      return;
    }
    page = doc["page"];
    if (page < 0 || page >= P_COUNT) {
      rejectCommand("нет такой страницы");
      return;
    }
    sprintf(text, "page:%d:%lld", page, ts);
  } else {
    rejectCommand("неизвестная команда");
    return;
  }

  // 2. Проверяем подпись
  if (!sameSignature(signature, makeSignature(text))) {
    rejectCommand("неверная подпись");
    return;
  }

  // 3. Проверяем время: команда не старше 2 минут и новее предыдущей
  if (!timeOk()) {
    rejectCommand("часы ещё не синхронизированы");
    return;
  }
  long long nowMs = (long long)time(nullptr) * 1000;
  long long age = nowMs - ts;
  if (age > MAX_CMD_AGE || age < -MAX_CMD_AGE) {
    rejectCommand("команда слишком старая");
    return;
  }
  if (ts <= lastCommandTime) {
    rejectCommand("повтор старой команды");
    return;
  }

  // запоминаем время команды во флеш-памяти, чтобы повтор не сработал даже после перезагрузки
  lastCommandTime = ts;
  Preferences prefs;
  prefs.begin("mqtt", false);
  prefs.putULong64("ts", ts);
  prefs.end();

  // 4. Выполняем
  if (action == "water") {
    const char* error = waterNow(seconds);
    if (error) {
      Serial.print("[MQTT] полив не начат: ");
      Serial.println(error);
    } else {
      logEvent("Полив %d с по MQTT", seconds);
    }
  } else if (action == "stop") {
    stopPump();
  } else if (action == "auto") {
    plantSettings().autoWater = autoOn;
    saveSettings();
    if (autoOn) {
      logEvent("Автополив вкл по MQTT");
    } else {
      logEvent("Автополив выкл по MQTT");
    }
  } else if (action == "face") {
    forceMood((Mood)faceMood, FACE_SHOW_MS);
    logEvent("Эмоция %s по MQTT", moodName((Mood)faceMood));
  } else if (action == "page") {
    setPage(page);
    logEvent("Страница %d по MQTT", page);
  }

  sendData();   // сразу показать панели новое состояние
}

// Вызывается библиотекой, когда приходит сообщение из подписанного топика.
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  // печатаем, что пришло (как в Lab 3)
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print("[MQTT] Received on ");
  Serial.print(topic);
  Serial.print(": ");
  Serial.println(message);

  if (strcmp(topic, TOPIC_CMD) == 0) {
    handleCommand(payload, length);
  }
}

// ---------- Подключение к брокеру ----------
// В Lab 3 подключение ждёт в цикле while с delay(5000). Здесь так нельзя:
// в том же loop() работает насос, экран и кнопка, и задержка их бы "заморозила"
// (например, насос не выключился бы вовремя). Поэтому одна попытка за вызов,
// а повтор — из mqttLoop() через 10 секунд.

void connectMQTT() {
  Serial.println("[MQTT] Connecting to MQTT broker...");

  // Last Will: если горшок пропадёт, брокер сам запишет "offline" в status
  bool ok = mqtt_client.connect(mqttClientId.c_str(), MQTT_USER, MQTT_PASSWORD,
                                TOPIC_STATUS, 1, true, "offline");
  if (!ok) {
    Serial.print("[MQTT] Connection failed, rc=");
    Serial.println(mqtt_client.state());
    return;
  }

  Serial.println("[MQTT] Connected to MQTT broker!");
  logEvent("MQTT: подключён к брокеру");
  mqttWasConnected = true;

  mqtt_client.subscribe(TOPIC_CMD, 1);           // слушаем команды (QoS 1)
  Serial.print("[MQTT] Subscribed to topic: ");
  Serial.println(TOPIC_CMD);

  publishMessage(TOPIC_STATUS, "online");        // сообщаем, что мы в сети
  sendData();                                    // и сразу отправляем все данные
  sendHistory(true);                             // историю тоже, даже если она не менялась
}

// ---------- begin и loop ----------

void mqttBegin() {
  // вспоминаем время последней команды (защита от повтора)
  Preferences prefs;
  prefs.begin("mqtt", true);
  lastCommandTime = prefs.getULong64("ts", 0);
  prefs.end();

  // уникальное имя клиента из MAC-адреса платы: pot-A1B2C3D4E5F6
  mqttClientId = "pot-" + WiFi.macAddress();
  mqttClientId.replace(":", "");

  mqtt_client.setServer(MQTT_HOST, MQTT_PORT);
  mqtt_client.setCallback(mqttCallback);
  mqtt_client.setBufferSize(8192);      // история за 24 часа занимает несколько КБ
  mqtt_client.setKeepAlive(15);         // брокер поймёт, что горшок пропал, примерно через 20 с
  mqtt_client.setSocketTimeout(3);
}

void mqttLoop() {
  // нет Wi-Fi — MQTT не работает
  if (!wifiOnline()) {
    return;
  }

  // подключены — принимаем сообщения и каждые 5 с отправляем данные (как в Lab 3)
  if (mqtt_client.connected()) {
    mqtt_client.loop();
    if (millis() - lastSendTime >= SEND_INTERVAL) {
      lastSendTime = millis();
      sendData();
    }
    return;
  }

  // связь была, но пропала
  if (mqttWasConnected) {
    Serial.println("[MQTT] MQTT disconnected! Reconnecting...");
    mqttWasConnected = false;
    lastConnectTry = 0;      // пробуем переподключиться сразу
  }

  // не подключены — пробуем раз в 10 секунд
  if (lastConnectTry == 0 || millis() - lastConnectTry >= RECONNECT_TIME) {
    lastConnectTry = millis();
    connectMQTT();
  }
}
