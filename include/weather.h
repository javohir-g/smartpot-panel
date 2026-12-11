#pragma once



#include <Arduino.h>

struct WeatherNow {
  bool  ok;                  
  float temp, tmax, tmin;    
  int   code;                
  bool  day;                 
  uint32_t at;               
};

namespace weather {
  void begin();
  void loop();                               

  
  bool timeOk();                             
  void setTzMinutes(int tz);                 
  int  tzMinutes();

  
  bool hasPlace();
  const String& city();
  float lat();
  float lon();
  void setPlace(float lat, float lon, const String& city);
  const WeatherNow& now();
  void refresh();                            
  String geocode(const String& query);       

  const char* codeText(int code);
  const String& lastHttpError();            

  
  void setSim(bool on, float temp, int code, bool day);
  bool simulated();
  bool available();                          
}
