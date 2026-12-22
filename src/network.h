#pragma once
#include <Arduino.h>

// Łączy z Wi-Fi (w razie potrzeby otwiera portal "Panda-Setup"),
// uruchamia panel WWW, mDNS, OTA i MQTT w osobnym zadaniu na rdzeniu 0.
void netBegin();

// Kasuje zapisane Wi-Fi i restartuje (portal konfiguracyjny przy starcie).
void netResetWifi();

// Wywołaj po zmianie miny, żeby HA dostał aktualny stan.
void netNotifyMood();

// Głaskanie: krótkie (false) albo długie (true) – trafia do HA jako zdarzenie.
void netNotifyTouch(bool longPress);
