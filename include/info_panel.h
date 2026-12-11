#pragma once


#include <TFT_eSPI.h>

namespace info {
  enum Page : uint8_t { P_SENSORS, P_CLOCK, P_WEATHER, P_PLANT, P_BATTERY, P_WIFI, P_COUNT };

  void begin();                            
  void draw(TFT_eSPI& tft, bool force);    

  void nextPage();
  void setPage(int p);                     
  int  page();
  void setRotate(int seconds);             
  int  rotate();
  void setMask(uint8_t m);                 
  uint8_t pageMask();
  const char* pageName(int p);
}
