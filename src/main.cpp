// Panda z animowanymi oczami – ESP32-S3 + 2x GC9A01
#include <Arduino.h>
#include "config.h"
#include "eyes.h"
#include "network.h"

#ifndef PIN_BUTTON
#define PIN_BUTTON 0
#endif

#ifndef PIN_TOUCH
#define PIN_TOUCH 4
#endif

volatile uint32_t touchRaw = 0, touchBase = 0, touchThr = 0;
volatile bool touchActive = false;
volatile float fpsNow = 0;
uint32_t panda_spi_hz = 40000000;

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

// ---------- tryb nocny: sprawdzane co sekundę wg czasu z NTP
static void handleNight() {
  static uint32_t last = 0;
  if (millis() - last < 1000) return;
  last = millis();
  bool night = false;
  struct tm t;
  if (settings.nightOn && settings.nightFrom != settings.nightTo && getLocalTime(&t, 0)) {
    int h = t.tm_hour, a = settings.nightFrom, b = settings.nightTo;
    night = a > b ? (h >= a || h < b) : (h >= a && h < b);
  }
  eyesSetNight(night);
}

// ---------- głaskanie: pojemnościowy czujnik dotyku ESP32-S3
// Na S3 odczyt ROŚNIE przy dotyku. Bazę liczymy przy starcie i powoli śledzimy (temperatura, wilgoć).
static void handleTouch() {
  static uint32_t last = 0, pressStart = 0;
  static float base = 0;
  static uint8_t hits = 0;
  static bool pressed = false, longDone = false;
  if (!settings.touchOn) { touchActive = false; return; }
  if (millis() - last < 40) return;
  last = millis();

  uint32_t v = touchRead(PIN_TOUCH);
  if (base == 0) base = v;
  float ratio = 0.03f + (100 - settings.touchSens) / 100.0f * 0.27f;   // 100% czułości = 3% ponad bazę
  uint32_t thr = (uint32_t)(base * ratio) + 20;
  bool over = v > base + thr;
  hits = over ? min(hits + 1, 3) : 0;
  bool now = hits >= 2;
  if (!over) base += (v - base) * 0.01f;
  touchRaw = v; touchBase = (uint32_t)base; touchThr = (uint32_t)base + thr; touchActive = now;

  uint32_t ms = millis();
  if (now && !pressed) {
    pressed = true; pressStart = ms; longDone = false;
    eyesWake(30000);
  } else if (now && pressed && !longDone && ms - pressStart > 1500) {
    longDone = true;                         // długie głaskanie: serduszka
    eyesShowMood(MOOD_HEARTS, 6000);
    netNotifyTouch(true);
  } else if (!now && pressed) {
    pressed = false;
    if (!longDone && ms - pressStart > 60) { // krótkie dotknięcie: uśmiech
      eyesShowMood(MOOD_HAPPY, 4000);
      netNotifyTouch(false);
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
  panda_spi_hz = settings.spiFast ? 80000000 : 40000000;
  eyesBegin();
  netBegin();
}

void loop() {
  handleButton();
  handleNight();
  handleTouch();
  eyesLoop();
  // pomiar FPS w konsoli co 10 s
  static uint32_t frames = 0, t0 = millis();
  frames++;
  if (millis() - t0 > 5000) {
    fpsNow = eyesAsleep() ? 0 : frames * 1000.0f / (millis() - t0);
    Serial.printf("[oczy] %.1f FPS\n", fpsNow);
    frames = 0;
    t0 = millis();
  }
}
