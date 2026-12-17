#pragma once

#include <Arduino.h>

// Ссылка для QR-кода "добавить горшок в приложение q.pot":
//   qpot://add?n=<имя>&t=<MQTT-топик>&k=<DEVICE_TOKEN>[&b=<wss-адрес брокера>]
// Приложение сканирует QR и само заполняет имя, топик, ключ (и брокер).
String appPairLink();
