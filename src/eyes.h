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
void eyesSetProgress(int pct);                 // postęp (0..100) jako pierścień wokół oka; <0 wyłącza                               // puszczenie oczka
// Spojrzenie w kierunku x,y (-1..1; x<0 = w lewo patrząc na pandę, y<0 = w górę) przez ms
void eyesLookAt(float x, float y, uint32_t ms);
void eyesRequestRotation();                    // po zmianie obrotu w ustawieniach

Mood eyesBaseMood();
Mood eyesCurrentMood();

// Statyczny komunikat na obu ekranach (np. instrukcja konfiguracji Wi-Fi)
void eyesShowMessage(const char* line1, const char* line2, const char* line3 = nullptr);
