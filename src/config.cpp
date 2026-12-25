#include "config.h"
#include <Preferences.h>

const char* const MOOD_IDS[MOOD_COUNT] = {
  "normalna", "szczesliwa", "senna", "zdziwiona", "zla",
  "smutna", "serduszka", "gwiazdki", "spi"
};

const char* const MOOD_NAMES[MOOD_COUNT] = {
  "Normalna", "Szczęśliwa", "Senna", "Zdziwiona", "Zła",
  "Smutna", "Serduszka", "Gwiazdki", "Śpi"
};

const char* const STYLE_IDS[STYLE_COUNT] = { "kawaii", "kot", "robot", "smok", "sowa", "galaktyka", "pixel", "minimal", "licznik" };
const char* const STYLE_NAMES[STYLE_COUNT] = { "Kawaii", "Kot", "Robot", "Smok", "Sowa", "Galaktyka", "Pixel", "Minimal", "Licznik" };

const char* const ICON_IDS[ICON_COUNT] = {
  "drukarka", "zmywarka", "pralka", "poczta", "dzwonek", "uwaga", "ok",
  "choinka", "prezent", "fajerwerki", "medal", "rower", "triathlon", "brama", "lapka", "wlasna"
};
const char* const ICON_NAMES[ICON_COUNT] = {
  "Drukarka", "Zmywarka", "Pralka", "Poczta", "Dzwonek", "Uwaga", "OK",
  "Choinka", "Prezent", "Fajerwerki", "Medal", "Rower", "Triathlon", "Brama garażu", "Łapka", "Własna"
};

int iconFromId(const char* id) {
  if (!id) return -1;
  for (int i = 0; i < ICON_COUNT; i++) {
    if (strcasecmp(id, ICON_IDS[i]) == 0) return i;
  }
  return -1;
}

Settings settings;
static Preferences prefs;

int styleFromId(const char* id) {
  if (!id) return -1;
  for (int i = 0; i < STYLE_COUNT; i++) {
    if (strcasecmp(id, STYLE_IDS[i]) == 0) return i;
  }
  if (isdigit((unsigned char)id[0])) {
    int n = atoi(id);
    if (n >= 0 && n < STYLE_COUNT) return n;
  }
  return -1;
}

const char* const CLOCK_IDS[CLOCK_STYLE_COUNT]   = { "cyfrowy", "analogowy", "pierscienie", "nixie" };
const char* const CLOCK_NAMES[CLOCK_STYLE_COUNT] = { "Cyfrowy", "Analogowy", "Pierścienie", "Nixie" };

void switchStyle(uint8_t style) {
  if (style >= STYLE_COUNT) return;
  settings.styleIris[settings.eyeStyle] = settings.irisColor;  // zapamiętaj kolor obecnego stylu
  settings.eyeStyle = style;
  settings.irisColor = settings.styleIris[style];              // przywróć kolor nowego stylu
}

int moodFromId(const char* id) {
  if (!id) return -1;
  for (int i = 0; i < MOOD_COUNT; i++) {
    if (strcasecmp(id, MOOD_IDS[i]) == 0) return i;
  }
  // pozwól też na numer
  if (isdigit((unsigned char)id[0])) {
    int n = atoi(id);
    if (n >= 0 && n < MOOD_COUNT) return n;
  }
  return -1;
}

static void loadStr(const char* key, char* dst, size_t len) {
  String v = prefs.getString(key, dst);
  strlcpy(dst, v.c_str(), len);
}

void settingsLoad() {
  prefs.begin("panda", true);
  settings.eyeStyle    = prefs.getUChar("style", settings.eyeStyle);
  settings.irisColor   = prefs.getUInt("iris",  settings.irisColor);
  settings.pupilColor  = prefs.getUInt("pupil", settings.pupilColor);
  settings.bgColor     = prefs.getUInt("bg",    settings.bgColor);
  settings.heartColor  = prefs.getUInt("heart", settings.heartColor);
  settings.starColor   = prefs.getUInt("star",  settings.starColor);
  settings.irisSize    = prefs.getUChar("irisS",  settings.irisSize);
  settings.pupilSize   = prefs.getUChar("pupS",   settings.pupilSize);
  settings.blinkEvery  = prefs.getUChar("blink",  settings.blinkEvery);
  settings.lookAmount  = prefs.getUChar("look",   settings.lookAmount);
  settings.rotLeft     = prefs.getUChar("rotL",   settings.rotLeft);
  settings.rotRight    = prefs.getUChar("rotR",   settings.rotRight);
  settings.defaultMood = prefs.getUChar("defM",   settings.defaultMood);
  settings.blush       = prefs.getBool("blush",   settings.blush);
  settings.quirks      = prefs.getUChar("quirk",  settings.quirks);
  settings.xmas        = prefs.getBool("xmas",    settings.xmas);
  settings.nightOn   = prefs.getBool("nOn",   settings.nightOn);
  settings.nightFrom = prefs.getUChar("nFrom", settings.nightFrom);
  settings.nightTo   = prefs.getUChar("nTo",   settings.nightTo);
  settings.touchOn   = prefs.getBool("tOn",   settings.touchOn);
  settings.autoUpdate = prefs.getBool("aUpd", settings.autoUpdate);
  settings.spiFast    = prefs.getBool("spiF", settings.spiFast);
  settings.clockOn    = prefs.getBool("clkOn", settings.clockOn);
  settings.clockEvery = prefs.getUChar("clkEv", settings.clockEvery);
  settings.clockSecs  = prefs.getUChar("clkSec", settings.clockSecs);
  settings.clockStyle = prefs.getUChar("clkSt", settings.clockStyle);
  settings.clockSwap  = prefs.getBool("clkSw", settings.clockSwap);
  if (settings.clockStyle >= CLOCK_STYLE_COUNT) settings.clockStyle = 0;
  settings.touchSens = prefs.getUChar("tSens", settings.touchSens);
  for (int i = 0; i < STYLE_COUNT; i++) {
    char k[8]; snprintf(k, sizeof(k), "sIris%d", i);
    settings.styleIris[i] = prefs.getUInt(k, settings.styleIris[i]);
  }
  settings.styleIris[settings.eyeStyle] = settings.irisColor;
  loadStr("host",  settings.hostname,  sizeof(settings.hostname));
  loadStr("ppass", settings.panelPass, sizeof(settings.panelPass));
  loadStr("mHost", settings.mqttHost,  sizeof(settings.mqttHost));
  settings.mqttPort = prefs.getUShort("mPort", settings.mqttPort);
  loadStr("mUser", settings.mqttUser,  sizeof(settings.mqttUser));
  loadStr("mPass", settings.mqttPass,  sizeof(settings.mqttPass));
  loadStr("topic", settings.baseTopic, sizeof(settings.baseTopic));
  prefs.end();

  if (settings.defaultMood >= MOOD_COUNT) settings.defaultMood = MOOD_NORMAL;
  if (settings.eyeStyle >= STYLE_COUNT) settings.eyeStyle = STYLE_KAWAII;
  if (settings.hostname[0] == 0) strlcpy(settings.hostname, "panda", sizeof(settings.hostname));
  if (settings.baseTopic[0] == 0) strlcpy(settings.baseTopic, "panda", sizeof(settings.baseTopic));
}

void settingsSave() {
  prefs.begin("panda", false);
  prefs.putUChar("style", settings.eyeStyle);
  prefs.putUInt("iris",  settings.irisColor);
  prefs.putUInt("pupil", settings.pupilColor);
  prefs.putUInt("bg",    settings.bgColor);
  prefs.putUInt("heart", settings.heartColor);
  prefs.putUInt("star",  settings.starColor);
  prefs.putUChar("irisS", settings.irisSize);
  prefs.putUChar("pupS",  settings.pupilSize);
  prefs.putUChar("blink", settings.blinkEvery);
  prefs.putUChar("look",  settings.lookAmount);
  prefs.putUChar("rotL",  settings.rotLeft);
  prefs.putUChar("rotR",  settings.rotRight);
  prefs.putUChar("defM",  settings.defaultMood);
  prefs.putBool("blush",  settings.blush);
  prefs.putUChar("quirk", settings.quirks);
  prefs.putBool("xmas",   settings.xmas);
  prefs.putBool("nOn",   settings.nightOn);
  prefs.putUChar("nFrom", settings.nightFrom);
  prefs.putUChar("nTo",   settings.nightTo);
  prefs.putBool("tOn",   settings.touchOn);
  prefs.putBool("aUpd",  settings.autoUpdate);
  prefs.putBool("spiF",  settings.spiFast);
  prefs.putBool("clkOn",  settings.clockOn);
  prefs.putUChar("clkEv", settings.clockEvery);
  prefs.putUChar("clkSec", settings.clockSecs);
  prefs.putUChar("clkSt", settings.clockStyle);
  prefs.putBool("clkSw",  settings.clockSwap);
  prefs.putUChar("tSens", settings.touchSens);
  settings.styleIris[settings.eyeStyle] = settings.irisColor;
  for (int i = 0; i < STYLE_COUNT; i++) {
    char k[8]; snprintf(k, sizeof(k), "sIris%d", i);
    prefs.putUInt(k, settings.styleIris[i]);
  }
  prefs.putString("host",  settings.hostname);
  prefs.putString("ppass", settings.panelPass);
  prefs.putString("mHost", settings.mqttHost);
  prefs.putUShort("mPort", settings.mqttPort);
  prefs.putString("mUser", settings.mqttUser);
  prefs.putString("mPass", settings.mqttPass);
  prefs.putString("topic", settings.baseTopic);
  prefs.end();
}

void settingsFactoryReset() {
  prefs.begin("panda", false);
  prefs.clear();
  prefs.end();
}

String colorToHex(uint32_t rgb) {
  char buf[8];
  snprintf(buf, sizeof(buf), "#%06X", (unsigned)(rgb & 0xFFFFFF));
  return String(buf);
}

bool hexToColor(const char* hex, uint32_t& out) {
  if (!hex) return false;
  if (hex[0] == '#') hex++;
  if (strlen(hex) != 6) return false;
  for (int i = 0; i < 6; i++) if (!isxdigit((unsigned char)hex[i])) return false;
  out = strtoul(hex, nullptr, 16);
  return true;
}
