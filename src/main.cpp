// Panda z animowanymi oczami – ESP32-S3 + 2x GC9A01
#include <Arduino.h>
#include "config.h"
#include "eyes.h"
#include "network.h"

#ifndef PIN_BUTTON
#define PIN_BUTTON 0
#endif

static uint32_t btnDown = 0;
static bool btnLongDone = false;

static void handleButton() {
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  uint32_t now = millis();
  if (pressed) {
    if (btnDown == 0) { btnDown = now; btnLongDone = false; }
    if (!btnLongDone && now - btnDown > 5000) {
      // przytrzymanie 5 s: konfiguracja Wi-Fi od nowa
      btnLongDone = true;
      eyesShowMessage("Reset Wi-Fi", "Restart...", "potem siec Panda-Setup");
      delay(1500);
      netResetWifi();
    }
  } else if (btnDown) {
    uint32_t held = now - btnDown;
    btnDown = 0;
    if (!btnLongDone && held > 40 && held < 1000) {
      // krótkie naciśnięcie: następna mina (do testów)
      Mood next = (Mood)((eyesBaseMood() + 1) % MOOD_COUNT);
      eyesSetBaseMood(next);
      netNotifyMood();
      Serial.printf("[oczy] mina: %s\n", MOOD_IDS[next]);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\nPanda %s\n", FW_VERSION);
  Serial.printf("PSRAM: %u B\n", (unsigned)ESP.getPsramSize());

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  randomSeed(esp_random());

  settingsLoad();
  eyesBegin();
  netBegin();
}

void loop() {
  handleButton();
  eyesLoop();
  // pomiar FPS w konsoli co 10 s
  static uint32_t frames = 0, t0 = millis();
  frames++;
  if (millis() - t0 > 10000) {
    Serial.printf("[oczy] %.1f FPS\n", frames * 1000.0f / (millis() - t0));
    frames = 0;
    t0 = millis();
  }
}
