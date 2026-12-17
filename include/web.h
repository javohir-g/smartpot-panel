#pragma once

#include <Arduino.h>
#include "emotions.h"

void webBegin();
void webLoop();

Mood currentMood();     // определена в main.cpp
