#pragma once

#include <Arduino.h>
#include "emotions.h"

struct Settings {
  uint16_t soilDryRaw;
  uint16_t soilWetRaw;
  uint8_t  thresholdPct;
  uint8_t  pumpSeconds;
  uint16_t cooldownMin;
  bool     autoWater;
};

struct Readings {
  bool  soilOk;  float soilPct;
  bool  airOk;   float tempC, airHumPct;
  bool  sensorError;
  bool  batOk; float batV, batPct;
};

struct HistPoint { uint32_t t; float soil, temp, hum; };
struct PlantEvent { uint32_t t; char text[48]; };

void plantBegin();
void plantUpdate(uint32_t now);

const Readings& plantReadings();
Settings& plantSettings();
void saveSettings();
bool calibrateSoil(bool dry);

PlantState getPlantState();

bool pumpAvailable();
bool isPumping();
uint32_t pumpLeftMs();
const char* waterNow(uint8_t seconds);
void stopPump();
int32_t lastWateredAgoS();
uint16_t waterCount();

int historyCount();
const HistPoint& historyPoint(int i);
int eventCount();
const PlantEvent& eventAt(int i);
void logEvent(const char* fmt, ...);

