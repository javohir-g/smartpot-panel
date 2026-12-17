#pragma once

#include <Arduino.h>

// Подпись команды: HMAC-SHA256(DEVICE_TOKEN, text), 64 hex-символа.
String makeSignature(const char* text);

// Сравнить две подписи (без утечки по времени).
bool sameSignature(String a, String b);
