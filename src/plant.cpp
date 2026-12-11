#include "plant.h"
#include "config.h"
#include <Preferences.h>
#include <DHT.h>
#include <stdarg.h>

namespace plant {

static Settings S;
static Readings R;
static Preferences prefs;
static DHT dht(PIN_DHT, DHT_TYPE);
static uint8_t dhtFails = 0;

static uint32_t lastRead = 0, lastHist = 0;
static bool pumpOn = false;
static uint32_t pumpStart = 0, pumpDur = 0, lastWaterEnd = 0;
static bool everWatered = false;
static uint16_t waterCnt = 0;

static HistPoint hist[HISTORY_LEN];
static int histHead = 0, histCnt = 0;
static const int EV_LEN = 16;
static PlantEvent ev[EV_LEN];
static int evHead = 0, evCnt = 0;

static const uint32_t JUST_WATERED_MS = 60000;
static SimValues SIMV = {false, 45, 23, 50, 76};
static float batFilt = NAN;

void logEvent(const char* fmt, ...) {
  PlantEvent& e = ev[evHead];
  e.t = millis() / 1000;
  va_list ap; va_start(ap, fmt);
  vsnprintf(e.text, sizeof(e.text), fmt, ap);
  va_end(ap);
  evHead = (evHead + 1) % EV_LEN;
  if (evCnt < EV_LEN) evCnt++;
  Serial.printf("[событие] %s\n", e.text);
}

int eventCount() { return evCnt; }
const PlantEvent& event(int i) { return ev[(evHead - 1 - i + EV_LEN * 2) % EV_LEN]; }

int historyCount() { return histCnt; }
const HistPoint& history(int i) { return hist[(histHead - histCnt + i + HISTORY_LEN) % HISTORY_LEN]; }

static void loadSettings() {
  prefs.begin("pot", true);
  S.soilDryRaw   = prefs.getUShort("dry",  DEF_SOIL_DRY_RAW);
  S.soilWetRaw   = prefs.getUShort("wet",  DEF_SOIL_WET_RAW);
  S.thresholdPct = prefs.getUChar ("thr",  DEF_THRESHOLD_PCT);
  S.pumpSeconds  = prefs.getUChar ("sec",  DEF_PUMP_SECONDS);
  S.cooldownMin  = prefs.getUShort("cool", DEF_COOLDOWN_MIN);
  S.autoWater    = prefs.getBool  ("auto", DEF_AUTO_WATER);
  prefs.end();
}

void saveSettings() {
  S.thresholdPct = constrain(S.thresholdPct, 1, 95);
  S.pumpSeconds  = constrain(S.pumpSeconds, 1, PUMP_MAX_SECONDS);
  S.soilDryRaw   = constrain(S.soilDryRaw, 0, 4095);
  S.soilWetRaw   = constrain(S.soilWetRaw, 0, 4095);
  prefs.begin("pot", false);
  prefs.putUShort("dry", S.soilDryRaw);
  prefs.putUShort("wet", S.soilWetRaw);
  prefs.putUChar ("thr", S.thresholdPct);
  prefs.putUChar ("sec", S.pumpSeconds);
  prefs.putUShort("cool", S.cooldownMin);
  prefs.putBool  ("auto", S.autoWater);
  prefs.end();
}

Settings& settings() { return S; }
const Readings& readings() { return R; }

bool anySensor() { return HAS_SOIL || HAS_DHT || SIMV.on; }
bool pumpAvailable() { return HAS_PUMP || SIMV.on; }

static int readSoilRaw() {
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(PIN_SOIL);
  return sum / 8;
}

static float soilPctFromRaw(int raw) {
  if (S.soilDryRaw == S.soilWetRaw) return NAN;
  float p = (float)((int)S.soilDryRaw - raw) * 100.0f / ((int)S.soilDryRaw - (int)S.soilWetRaw);
  return constrain(p, 0.0f, 100.0f);
}

bool calibrate(bool dry) {
  if (!HAS_SOIL) return false;
  int raw = readSoilRaw();
  if (dry) S.soilDryRaw = raw; else S.soilWetRaw = raw;
  saveSettings();
  logEvent("Калибровка «%s»: %d", dry ? "сухо" : "мокро", raw);
  return true;
}


static float batPctFromV(float v) {
  static const float T[][2] = {{3.00f, 0}, {3.30f, 2}, {3.40f, 5}, {3.50f, 10}, {3.60f, 20}, {3.70f, 35},
                               {3.80f, 50}, {3.90f, 65}, {4.00f, 78}, {4.10f, 90}, {4.20f, 100}};
  if (v <= T[0][0]) return 0;
  for (int i = 1; i < 11; i++)
    if (v < T[i][0]) return T[i - 1][1] + (v - T[i - 1][0]) / (T[i][0] - T[i - 1][0]) * (T[i][1] - T[i - 1][1]);
  return 100;
}

static void readBattery() {
  R.batOk = false; R.batV = R.batPct = NAN;
  if (!HAS_BATTERY) return;
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_BATTERY);
  float v = mv / 8.0f / 1000.0f * BATTERY_DIVIDER;
  if (v < 2.5f) return;                            
  batFilt = isnan(batFilt) || fabsf(v - batFilt) > 0.3f ? v : batFilt * 0.8f + v * 0.2f;
  R.batOk = true; R.batV = batFilt; R.batPct = batPctFromV(batFilt);
}

static void readSensors() {
  R.sensorError = false;

  R.soilOk = HAS_SOIL;
  if (HAS_SOIL) { R.soilRaw = readSoilRaw(); R.soilPct = soilPctFromRaw(R.soilRaw); }
  else          { R.soilRaw = -1; R.soilPct = NAN; }

  R.airOk = false; R.tempC = R.airHumPct = NAN;
  if (HAS_DHT) {
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (isnan(t) || isnan(h)) {
      if (dhtFails < 255) dhtFails++;
      if (dhtFails == 3) logEvent("DHT не отвечает");
      if (dhtFails >= 3) R.sensorError = true;
    } else {
      dhtFails = 0; R.airOk = true; R.tempC = t; R.airHumPct = h;
    }
  }

  readBattery();

  if (SIMV.on) {                                   
    R.batOk = !isnan(SIMV.bat); R.batPct = SIMV.bat;
    R.batV = R.batOk ? 3.0f + 1.2f * SIMV.bat / 100 : NAN;
    R.sensorError = false;
    R.soilOk = !isnan(SIMV.soil); R.soilRaw = -1; R.soilPct = SIMV.soil;
    R.airOk = !isnan(SIMV.temp) || !isnan(SIMV.hum); R.tempC = SIMV.temp; R.airHumPct = SIMV.hum;
  }
}

#if PUMP_PWM
static const int PUMP_DUTY_MAX = 255 * PUMP_POWER_PCT / 100;
static int pumpDuty = -1;                          
static void writePumpDuty(int d) {
  if (d == pumpDuty) return;
  pumpDuty = d;
  analogWrite(PIN_PUMP, d);
}
#endif

static void setPump(bool on) {
  pumpOn = on;
  if (!HAS_PUMP || (on && SIMV.on)) return;
#if PUMP_PWM
  if (!on) writePumpDuty(0);                       
#else
  digitalWrite(PIN_PUMP, on ? PUMP_ACTIVE_LEVEL : !PUMP_ACTIVE_LEVEL);
#endif
}


static void pumpRamp(uint32_t now) {
#if PUMP_PWM
  if (!HAS_PUMP || !pumpOn || SIMV.on) return;
  uint32_t t = now - pumpStart;
  int d = t >= PUMP_SOFTSTART_MS ? PUMP_DUTY_MAX : (int)(PUMP_DUTY_MAX * t / PUMP_SOFTSTART_MS);
  writePumpDuty(max(d, 1));
#endif
}

const char* waterNow(uint8_t seconds) {
  if (!HAS_PUMP && !SIMV.on) return "насос не подключён (HAS_PUMP 0 в config.h)";
  if (pumpOn)     return "насос уже работает";
  seconds = constrain(seconds, 1, PUMP_MAX_SECONDS);
  pumpStart = millis(); pumpDur = seconds * 1000UL;
  setPump(true);
  logEvent("Полив %u с", seconds);
  return nullptr;
}

void stopPump() {
  if (!pumpOn) return;
  setPump(false);
  lastWaterEnd = millis(); everWatered = true; waterCnt++;
  if (SIMV.on && !isnan(SIMV.soil)) {              
    SIMV.soil = min(100.0f, SIMV.soil + (lastWaterEnd - pumpStart) / 1000.0f * 8);
    readSensors();
  }
}

const SimValues& sim() { return SIMV; }
void setSim(const SimValues& v) {
  bool was = SIMV.on;
  if (pumpOn && was != v.on) stopPump();
  SIMV = v;
  readSensors();
  if (was != v.on) logEvent(v.on ? "Имитация включена" : "Имитация выключена");
}

bool pumping() { return pumpOn; }
uint32_t pumpLeftMs() { return pumpOn ? pumpDur - min(pumpDur, millis() - pumpStart) : 0; }
int32_t lastWateredAgoS() { return everWatered ? (millis() - lastWaterEnd) / 1000 : -1; }
uint16_t waterCount() { return waterCnt; }

PlantState state() {
  PlantState s;
  s.sensorError  = R.sensorError;
  s.pumping      = pumpOn;
  s.justWatered  = everWatered && millis() - lastWaterEnd < JUST_WATERED_MS;
  s.soilPct      = R.soilPct;     
  s.tempC        = R.tempC;       
  s.airHumPct    = R.airHumPct;
  s.thresholdPct = S.thresholdPct;
  return s;
}

static void addHistory(uint32_t now) {
  HistPoint& p = hist[histHead];
  p.t = now / 1000; p.soil = R.soilPct; p.temp = R.tempC; p.hum = R.airHumPct;
  histHead = (histHead + 1) % HISTORY_LEN;
  if (histCnt < HISTORY_LEN) histCnt++;
}

void begin() {
  loadSettings();
  if (HAS_PUMP) {
#if PUMP_PWM
    analogWriteFrequency(PUMP_PWM_HZ);
    writePumpDuty(0);
#else
    pinMode(PIN_PUMP, OUTPUT); setPump(false);
#endif
  }
  if (HAS_SOIL) analogSetPinAttenuation(PIN_SOIL, ADC_11db);
  if (HAS_BATTERY) analogSetPinAttenuation(PIN_BATTERY, ADC_11db);
  if (HAS_DHT) dht.begin();
  readSensors();
  lastRead = millis();
  logEvent("Горшок включён");
}

void update(uint32_t now) {
  
  if (pumpOn && (now - pumpStart >= pumpDur || now - pumpStart >= PUMP_MAX_SECONDS * 1000UL)) stopPump();
  pumpRamp(now);

  if (now - lastRead >= SENSOR_INTERVAL_MS) {
    lastRead = now;
    readSensors();

    
    bool cooled = !everWatered || now - lastWaterEnd >= S.cooldownMin * 60000UL;
    if (S.autoWater && pumpAvailable() && R.soilOk && !pumpOn && cooled &&
        R.soilPct < S.thresholdPct) {
      logEvent("Автополив: почва %.0f %% < %u %%", R.soilPct, S.thresholdPct);
      waterNow(S.pumpSeconds);
    }
  }

  if (histCnt == 0 || now - lastHist >= HISTORY_STEP_S * 1000UL) { lastHist = now; addHistory(now); }
}

}  
