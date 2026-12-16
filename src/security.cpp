// Проверка подписи команд.
//
// Панель и горшок знают общий секретный ключ DEVICE_TOKEN (он лежит в secrets.h).
// Панель подписывает текст команды этим ключом (HMAC-SHA256), горшок считает
// подпись сам и сравнивает. Без ключа правильную подпись подделать нельзя.

#include <mbedtls/md.h>
#include "security.h"
#include "secrets.h"

// Подпись = HMAC-SHA256(DEVICE_TOKEN, текст команды), записанная 64 hex-символами.
String makeSignature(const char* text) {
  byte hash[32];
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
                  (const byte*)DEVICE_TOKEN, strlen(DEVICE_TOKEN),
                  (const byte*)text, strlen(text),
                  hash);

  String hex = "";
  for (int i = 0; i < 32; i++) {
    char two[3];
    sprintf(two, "%02x", hash[i]);
    hex += two;
  }
  return hex;
}

// Сравниваем подписи целиком, не останавливаясь на первом отличии:
// так по времени проверки нельзя угадать подпись по одному символу.
bool sameSignature(String a, String b) {
  if (a.length() != b.length()) return false;
  int diff = 0;
  for (int i = 0; i < a.length(); i++) {
    diff = diff | (a[i] ^ b[i]);
  }
  return diff == 0;
}
