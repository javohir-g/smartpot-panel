#pragma once
// Скопируйте этот файл в include/secrets.h и впишите свои данные.
// secrets.h не попадает в git (.gitignore).

#define MQTT_HOST        "turin.iotserver.uz"
#define MQTT_PORT        2890
#define MQTT_USER        "userTTPU"
#define MQTT_PASSWORD    "your-password"
#define MQTT_BASE_TOPIC  "ttpu/iot/smartpot"

// Ключ подписи команд (HMAC-SHA256): длинная случайная строка, такая же на сервере/в панели
#define DEVICE_TOKEN     "change-me-to-a-long-random-string"
