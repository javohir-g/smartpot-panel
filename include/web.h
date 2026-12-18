#pragma once

#include <Arduino.h>
#include "emotions.h"

void webBegin();
void webLoop();

Mood currentMood();     // определена в main.cpp
void forceMood(Mood m, unsigned long ms);   // показать эмоцию ms миллисекунд (кнопка в приложении)
