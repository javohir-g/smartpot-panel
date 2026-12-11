#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>


enum Mood : uint8_t {
  MOOD_HAPPY,       
  MOOD_LOVE,        
  MOOD_NEUTRAL,     
  MOOD_THIRSTY,     
  MOOD_DRINKING,    
  MOOD_TOO_WET,     
  MOOD_HOT,         
  MOOD_COLD,        
  MOOD_DARK,        
  MOOD_TOO_BRIGHT,  
  MOOD_DRY_AIR,     
  MOOD_TANK_EMPTY,  
  MOOD_SLEEP,       
  MOOD_ERROR,       
  MOOD_HELLO,       
  MOOD_COUNT
};

struct PlantState {
  bool  sensorError;
  bool  pumping;
  bool  justWatered;    
  float soilPct;        
  float tempC;
  float airHumPct;
  uint8_t thresholdPct; 
};

#define MOOD_SOIL_TOO_WET   90
#define MOOD_TEMP_HOT       30
#define MOOD_TEMP_COLD      12
#define MOOD_AIR_DRY        30
#define MOOD_NEUTRAL_MARGIN 10

Mood selectMood(const PlantState& s);
const char* moodName(Mood m);        


void drawMood(TFT_eSPI& tft, Mood m, float t);
void resetMoodScreen();              



int moodFace(Mood m, uint32_t ms, uint64_t* rows, int& cols);


int  gagCount();
const char* gagName(int g);
void playGag(int g);                 
int  currentGag();                   
uint32_t gagElapsedMs();
bool gagAllowed(Mood m);             
uint32_t gagPauseMs();               
