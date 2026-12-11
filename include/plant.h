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
  bool  soilOk;  int soilRaw; float soilPct;
  bool  airOk;   float tempC, airHumPct;
  bool  sensorError;        
  bool  batOk; float batV, batPct;   
};




struct SimValues { bool on; float soil, temp, hum, bat; };

struct HistPoint { uint32_t t; float soil, temp, hum; };
struct PlantEvent { uint32_t t; char text[48]; };

namespace plant {
  void begin();
  void update(uint32_t now);                 

  const Readings& readings();
  Settings& settings();
  void saveSettings();
  bool calibrate(bool dry);                  

  bool anySensor();                          
  PlantState state();

  bool pumpAvailable();
  bool pumping();
  uint32_t pumpLeftMs();
  const char* waterNow(uint8_t seconds);     
  void stopPump();
  int32_t lastWateredAgoS();                 
  uint16_t waterCount();

  int historyCount();
  const HistPoint& history(int i);           
  int eventCount();
  const PlantEvent& event(int i);            
  void logEvent(const char* fmt, ...);

  void setSim(const SimValues& v);
  const SimValues& sim();
}
