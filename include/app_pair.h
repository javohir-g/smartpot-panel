#pragma once

#include <Arduino.h>

// Ссылка для QR-кода "добавить горшок в приложение q.pot":
//   qpot://add?n=<имя>&t=<MQTT-топик>&k=<DEVICE_TOKEN>[&s=<адрес сервера q.pot>]
// Приложение сканирует QR и само заполняет имя, топик, ключ (и сервер).
String appPairLink();
