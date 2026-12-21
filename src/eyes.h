#pragma once
#include "config.h"

void eyesBegin();
void eyesLoop();                               // rysuje jedną klatkę obu oczu

// Bezpieczne do wołania z innego zadania (sieć):
void eyesSetBaseMood(Mood m);                  // mina na stałe
void eyesShowMood(Mood m, uint32_t ms);        // mina chwilowa, potem powrót
void eyesBlink();
void eyesRequestRotation();                    // po zmianie obrotu w ustawieniach

Mood eyesBaseMood();
Mood eyesCurrentMood();

// Statyczny komunikat na obu ekranach (np. instrukcja konfiguracji Wi-Fi)
void eyesShowMessage(const char* line1, const char* line2, const char* line3 = nullptr);
