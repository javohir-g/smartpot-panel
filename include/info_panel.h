#pragma once

#include <TFT_eSPI.h>

enum Page : uint8_t { P_SENSORS, P_CLOCK, P_WEATHER, P_PLANT, P_BATTERY, P_WIFI, P_COUNT };

void infoBegin();
void infoDraw(TFT_eSPI& tft, bool force);

void nextPage();
void setPage(int p);
int  currentPage();
void setPageRotate(int seconds);
int  pageRotate();
void setPageMask(uint8_t m);
uint8_t pageMask();
