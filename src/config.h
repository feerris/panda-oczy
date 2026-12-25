#pragma once
#include <Arduino.h>

#define FW_VERSION "1.11.2"

enum Mood : uint8_t {
  MOOD_NORMAL = 0,
  MOOD_HAPPY,
  MOOD_SLEEPY,
  MOOD_SURPRISED,
  MOOD_ANGRY,
  MOOD_SAD,
  MOOD_HEARTS,
  MOOD_STARS,
  MOOD_SLEEP,
  MOOD_COUNT
};

// Identyfikatory używane w MQTT / HA / API (bez polskich znaków)
extern const char* const MOOD_IDS[MOOD_COUNT];
// Nazwy wyświetlane w panelu
extern const char* const MOOD_NAMES[MOOD_COUNT];

int moodFromId(const char* id);  // -1 gdy nieznany

enum EyeStyle : uint8_t {
  STYLE_KAWAII = 0,
  STYLE_CAT,
  STYLE_ROBOT,
  STYLE_DRAGON,
  STYLE_OWL,
  STYLE_GALAXY,
  STYLE_PIXEL,
  STYLE_MINIMAL,
  STYLE_GAUGE,
  STYLE_COUNT
};

extern const char* const STYLE_IDS[STYLE_COUNT];
extern const char* const STYLE_NAMES[STYLE_COUNT];
int styleFromId(const char* id);           // -1 gdy nieznany
void switchStyle(uint8_t style);           // zmienia styl: zapamiętuje kolor obecnego i wczytuje kolor nowego

// Ikony zdarzeń pokazywane zamiast oczu
enum EventIcon : uint8_t {
  ICON_PRINTER = 0,
  ICON_DISHWASHER,
  ICON_WASHER,
  ICON_MAIL,
  ICON_BELL,
  ICON_WARNING,
  ICON_OK,
  ICON_TREE,
  ICON_GIFT,
  ICON_FIREWORKS,
  ICON_MEDAL,
  ICON_BIKE,
  ICON_TRIATHLON,
  ICON_GATE,
  ICON_PAW,
  ICON_CUSTOM,   // własny obrazek z MQTT (panda/obrazek)
  ICON_COUNT
};
extern const char* const ICON_IDS[ICON_COUNT];
extern const char* const ICON_NAMES[ICON_COUNT];
int iconFromId(const char* id);            // -1 gdy nieznana

struct Settings {
  // --- wygląd oczu ---
  uint8_t  eyeStyle    = STYLE_KAWAII;
  uint32_t irisColor   = 0x6B3E1F;  // RGB
  uint32_t pupilColor  = 0x000000;
  uint32_t bgColor     = 0x000000;
  uint32_t heartColor  = 0xFF3B6B;
  uint32_t starColor   = 0xFFD23F;
  uint8_t  irisSize    = 100;  // promień tęczówki w px (60..115)
  uint8_t  pupilSize   = 60;   // promień źrenicy w px (20..90)
  uint8_t  blinkEvery  = 5;    // średnio co ile sekund mrugnięcie
  uint8_t  lookAmount  = 60;   // jak mocno się rozgląda (0..100)
  uint8_t  rotLeft     = 0;    // obrót ekranu 0..3 (x90°)
  uint8_t  rotRight    = 0;
  uint8_t  defaultMood = MOOD_NORMAL;
  bool     blush       = true; // rumieńce przy szczęśliwej minie
  uint8_t  quirks      = 50;   // charakter: jak często wybryki (0 = wyłączone)
  bool     xmas        = false; // tryb świąteczny: śnieg i świąteczne ikony
  bool     nightOn     = true;  // tryb nocny: ekrany gasną w podanych godzinach
  uint8_t  nightFrom   = 23;
  uint8_t  nightTo     = 6;
  bool     clockOn     = false; // zegar na oczach co clockEvery minut
  uint8_t  clockEvery  = 15;    // co ile minut (pełne wielokrotności, np. :00 :15 :30 :45)
  uint8_t  clockSecs   = 8;     // jak długo widać zegar
  uint8_t  clockStyle  = 0;     // 0 cyfrowy, 1 analogowy, 2 pierścienie, 3 nixie
  bool     clockSwap   = false; // zamiana stron: godziny na prawym oku
  bool     spiFast     = false; // SPI 80 MHz zamiast 40 MHz (szybciej, ale wymaga krótkich, pewnych połączeń)
  bool     autoUpdate  = true;  // nowa wersja instaluje się sama około 3:00
  bool     touchOn     = true;  // głaskanie: czujnik dotyku (taśma miedziana na PIN_TOUCH)
  uint8_t  touchSens   = 60;    // czułość 0..100
  uint32_t styleIris[STYLE_COUNT] = {0x6B3E1F, 0x9BC53D, 0x00D8FF, 0xFF6A00, 0xF2A21B, 0x7B4DFF, 0x4FC3F7, 0x161616, 0x3DDC84}; // zapamiętany kolor tęczówki każdego stylu

  // --- sieć ---
  char     hostname[32]  = "panda";
  char     panelPass[33] = "";
  char     mqttHost[64]  = "";
  uint16_t mqttPort      = 1883;
  char     mqttUser[33]  = "";
  char     mqttPass[65]  = "";
  char     baseTopic[33] = "panda";
};

extern Settings settings;

#define CLOCK_STYLE_COUNT 4
extern const char* const CLOCK_IDS[CLOCK_STYLE_COUNT];
extern const char* const CLOCK_NAMES[CLOCK_STYLE_COUNT];

// odczyt czujnika dotyku (do kalibracji w panelu)
extern volatile uint32_t touchRaw, touchBase, touchThr;
extern volatile bool touchActive;
extern volatile float fpsNow;     // klatki na sekundę (do panelu)

void settingsLoad();
void settingsSave();
void settingsFactoryReset();

String colorToHex(uint32_t rgb);
bool   hexToColor(const char* hex, uint32_t& out);
