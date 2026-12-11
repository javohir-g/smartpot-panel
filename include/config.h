#pragma once



#define WIFI_SSID      ""
#define WIFI_PASSWORD  ""
#define AP_SSID        "SmartPot"
#define AP_PASSWORD    "smartpot123"   



#define PIN_BUTTON      9    


#define PIN_TOUCH       21
#define TOUCH_ACTIVE_LEVEL HIGH   
#define PIN_SOIL        1    
#define PIN_DHT         2    
#define DHT_TYPE        DHT11   
#define PIN_PUMP        20   

#define PIN_BATTERY     0
#define BATTERY_DIVIDER 2.0f   




#define PUMP_PWM          1


#define PUMP_POWER_PCT    80
#define PUMP_SOFTSTART_MS 300    
#define PUMP_PWM_HZ       1000   

#define PUMP_ACTIVE_LEVEL HIGH



#define HAS_SOIL         1   
#define HAS_DHT          1   
#define HAS_PUMP         0   
#define HAS_BATTERY      0   
#define HAS_TOUCH        1   
#define HAS_MQTT         1   


#define HISTORY_STEP_S   300
#define HISTORY_LEN      288



#define FACE_STYLE_PIXEL 1


#define FACE_AREA_X 0
#define FACE_AREA_Y 0
#define FACE_AREA_W 170
#define FACE_AREA_H 170


#define SCREEN_ROTATION 0



#define DEF_SOIL_DRY_RAW     3000  
#define DEF_SOIL_WET_RAW     1300  
#define DEF_THRESHOLD_PCT    35    
#define DEF_PUMP_SECONDS     4     
#define DEF_COOLDOWN_MIN     30    
#define DEF_AUTO_WATER       true

#define PUMP_MAX_SECONDS     20    
#define SENSOR_INTERVAL_MS   2000

#if HAS_BATTERY && defined(TFT_BL) && TFT_BL == PIN_BATTERY
#error "PIN_BATTERY совпадает с пином подсветки TFT_BL"
#endif
