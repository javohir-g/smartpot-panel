#pragma once



#include <TFT_eSPI.h>
#include "config.h"

namespace face {

constexpr int W = FACE_AREA_W, H = FACE_AREA_H;   
constexpr int X0 = FACE_AREA_X, Y0 = FACE_AREA_Y; 

void begin(TFT_eSPI& tft);               
void clear();                            
void render(TFT_eSPI& tft);              

void setColor(uint8_t cr, uint8_t cg, uint8_t cb, uint8_t gr, uint8_t gg, uint8_t gb);


void capsule(float ax, float ay, float bx, float by, float r);   
void disc(float cx, float cy, float r);
void ring(float cx, float cy, float R, float w);                 
void arc(float cx, float cy, float R, float a0, float a1, float w);
void rbox(float cx, float cy, float hw, float hh, float r);
void rboxRing(float cx, float cy, float hw, float hh, float r, float w);
void halfDisc(float cx, float cy, float r, float rr);           
void halfDiscUp(float cx, float cy, float r, float rr);         
void star(float cx, float cy, float r);                         
void heart(float cx, float cy, float s);
void drop(float cx, float cy, float r);                         
void crescent(float cx, float cy, float r);                     
void lens(float cx, float cy, float hw, float hh);              

}  
