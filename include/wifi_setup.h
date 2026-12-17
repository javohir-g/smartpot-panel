#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

void wifiBegin();
void wifiLoop();

bool wifiOnline();                 // подключены к домашней сети
bool hotspotActive();              // включена точка доступа SmartPot
String currentWifiName();          // имя сети, к которой подключаемся / подключены
String wifiStateText();            // "setup", "connecting" или "online"
String wifiFailReason();           // почему не получилось подключиться

void connectToWifi(String name, String password);
void forgetWifi();                 // забыть сеть и перезагрузиться
void forgetWifiLater();            // то же, но через полсекунды (чтобы успеть ответить браузеру)

void showAddress(uint32_t ms);     // показать QR для приложения (и адрес панели) на экране
bool addressScreenShown();         // этот экран сейчас на экране
void switchAddressScreen();        // переключить: QR приложения <-> QR веб-панели
void hideAddress();                // закрыть экран с QR
bool drawWifiScreen(TFT_eSPI& tft);
