#pragma once






#include <Arduino.h>
#include <TFT_eSPI.h>
#include "emotions.h"

namespace web {
  void begin();
  void loop();
  bool online();                 
  String address();              
  bool drawScreen(TFT_eSPI& tft);
  void showAddress(uint32_t ms); 
  void forgetWifi();             
}


Mood currentMood();
bool demoMode();
void showMoodFor(Mood m, uint32_t ms);
