// QR-код для приложения q.pot.
//
// В QR лежит всё, что приложению нужно знать о горшке: имя, MQTT-топик
// и ключ для команд. Телефон сканирует QR — горшок добавлен, ничего вводить не надо.
// QR показывается только на экране самого горшка (по долгому касанию кнопки),
// поэтому ключ видит только тот, кто стоит рядом с горшком.

#include "app_pair.h"
#include "secrets.h"

// Имя горшка в приложении (можно задать в secrets.h)
#ifndef POT_NAME
#define POT_NAME "QPot-01"
#endif

// Кодируем символы, которые нельзя писать в ссылке как есть.
// Буквы, цифры и - _ . ~ / : оставляем: так QR получается меньше.
String encodeForLink(const char* text) {
  String out;
  for (const char* c = text; *c; c++) {
    if (isalnum(*c) || strchr("-_.~/:", *c)) {
      out += *c;
    } else {
      char hex[4];
      sprintf(hex, "%%%02X", (unsigned char)*c);
      out += hex;
    }
  }
  return out;
}

String appPairLink() {
  String link = "qpot://add?n=" + encodeForLink(POT_NAME);
  link += "&t=" + encodeForLink(MQTT_BASE_TOPIC);
  link += "&k=" + encodeForLink(DEVICE_TOKEN);
#ifdef MQTT_WS_URL
  // адрес брокера для телефона (WebSocket), если он известен
  link += "&b=" + encodeForLink(MQTT_WS_URL);
#endif
  return link;
}
