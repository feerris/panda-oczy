#pragma once
#include "config.h"

void eyesBegin();
void eyesLoop();                               // rysuje jedną klatkę obu oczu

// Bezpieczne do wołania z innego zadania (sieć):
void eyesSetBaseMood(Mood m);                  // mina na stałe
void eyesShowMood(Mood m, uint32_t ms);        // mina chwilowa, potem powrót
void eyesBlink();
void eyesWink();
void eyesShowIcon(int icon, uint32_t ms);      // ikona zdarzenia zamiast oczu
void eyesSetCustomImage(uint8_t* img, uint32_t rgb); // własny obrazek 240x240 (4 bity/px, malloc); przejmuje bufor, nullptr usuwa
void eyesSetProgress(int pct);                 // postęp (0..100) jako pierścień wokół oka; <0 wyłącza                               // puszczenie oczka
// Spojrzenie w kierunku x,y (-1..1; x<0 = w lewo patrząc na pandę, y<0 = w górę) przez ms
void eyesLookAt(float x, float y, uint32_t ms);
void eyesRequestRotation();
void eyesSetPower(int watts, int ftp);
void eyesShowCountdown(int days, uint32_t ms);
void eyesShowClock(uint32_t ms);                 // pokaż zegar teraz (panel, MQTT)  // ekran "N dni do startu"
// Dane wydruku: minuty do końca i kolor filamentu (RGB). Postęp przez eyesSetProgress.
void eyesSetPrintInfo(int minutesLeft, uint32_t filamentRGB);         // moc z trenażera dla stylu Licznik                    // po zmianie obrotu w ustawieniach

// Tryb nocny: w nocy ekrany gasną (po krótkiej "zasypiającej" minie).
void eyesSetNight(bool night);                 // wołane co sekundę z pętli głównej
void eyesWake(uint32_t ms);                    // obudź na chwilę (dotyk, komenda z panelu, ikona)
bool eyesAsleep();                             // ekrany wygaszone

Mood eyesBaseMood();
Mood eyesCurrentMood();

// Statyczny komunikat na obu ekranach (np. instrukcja konfiguracji Wi-Fi)
void eyesShowMessage(const char* line1, const char* line2, const char* line3 = nullptr);
