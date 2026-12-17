#pragma once

#include <Arduino.h>

struct WeatherNow {
  bool  ok;
  float temp;
  int   code;
  bool  day;
  uint32_t at;
};

void weatherBegin();
void weatherLoop();

bool timeOk();
void setTimezoneMinutes(int tz);
int  timezoneMinutes();

const String& weatherCity();
float weatherLat();
float weatherLon();
void setWeatherPlace(float lat, float lon, const String& city);
const WeatherNow& currentWeather();

String geocode(const String& query);

const String& weatherHttpError();

bool weatherAvailable();
