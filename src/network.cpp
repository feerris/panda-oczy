#include "network.h"
#include "config.h"
#include "eyes.h"
#include "webpage.h"
#include "icons.h"
#include "obrazek.h"

#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

#include "ca_roots.h"

#ifndef UPDATE_URL
#define UPDATE_URL "https://feerris.github.io/panda-oczy/"
#endif

static WebServer server(80);
static WiFiClient mqttNet;
static PubSubClient mqtt(mqttNet);

static String   deviceId;
static uint32_t nextMqttTry = 0;
static volatile bool mqttReconfigure = false;
static volatile bool moodDirty = true;
static volatile bool styleDirty = true;
static volatile bool xmasDirty = true;

// aktualizacja z internetu (GitHub Pages)
static String   latestVersion = "";
static String   updateStatus = "";          // "", "sprawdzanie", "pobieranie", "ok", "blad: ..."
static uint32_t nextUpdateCheck = 60000;    // pierwsze sprawdzenie minutę po starcie
static volatile bool updateCheckReq = false;
static volatile bool updateInstallReq = false;
static volatile bool updateDirty = true;
static int      lastPublishedMood = -1;
static bool     uploadAllowed = false;
static volatile bool restartPending = false;
static uint32_t restartAt = 0;

// ---------------------------------------------------------------- helpers

static String topic(const char* suffix) {
  return String(settings.baseTopic) + "/" + suffix;
}

static bool checkAuth() {
  if (settings.panelPass[0] == 0) return true;
  if (server.authenticate("admin", settings.panelPass)) return true;
  server.requestAuthentication(BASIC_AUTH, "Panda", "Podaj haslo panelu");
  return false;
}

static void scheduleRestart(uint32_t ms) {
  restartAt = millis() + ms;
  restartPending = true;
}

void netNotifyMood() { moodDirty = true; }
static volatile int touchEvt = 0;          // 1 = krótkie, 2 = długie
static volatile bool nightDirty = true;
void netNotifyTouch(bool longPress) { touchEvt = longPress ? 2 : 1; }

void netResetWifi() {
  WiFi.disconnect(true, true);
  delay(300);
  ESP.restart();
}

// ---------------------------------------------------------------- kierunek spojrzenia

// "lewo", "prawo", "gora", "dol", "srodek" (patrząc na pandę) albo JSON {"x":..,"y":..,"sekundy":..}
static bool parseLook(const String& msg, float& x, float& y, float& secs) {
  String k = msg;
  secs = 3;
  JsonDocument d;
  if (!deserializeJson(d, msg) && d.is<JsonObject>()) {
    secs = d["sekundy"] | 3.0f;
    if (d["x"].is<float>() || d["y"].is<float>()) {
      x = d["x"] | 0.0f;
      y = d["y"] | 0.0f;
      return true;
    }
    k = String((const char*)(d["kierunek"] | ""));
  }
  k.toLowerCase();
  k.trim();
  x = 0; y = 0;
  if (k.indexOf("lew") >= 0) x = -1;
  if (k.indexOf("praw") >= 0) x = 1;
  if (k.indexOf("gor") >= 0 || k.indexOf("gór") >= 0) y = -0.8f;
  if (k.indexOf("dol") >= 0 || k.indexOf("dół") >= 0) y = 0.8f;
  if (x == 0 && y == 0 && k.indexOf("srod") < 0 && k.indexOf("środ") < 0) return false;
  return true;
}

// ---------------------------------------------------------------- aktualizacja z internetu

static int cmpVersion(const String& a, const String& b) {
  int A[3] = {0, 0, 0}, B[3] = {0, 0, 0};
  sscanf(a.c_str(), "%d.%d.%d", &A[0], &A[1], &A[2]);
  sscanf(b.c_str(), "%d.%d.%d", &B[0], &B[1], &B[2]);
  for (int i = 0; i < 3; i++) if (A[i] != B[i]) return A[i] < B[i] ? -1 : 1;
  return 0;
}

static bool updateAvailable() {
  return latestVersion.length() > 0 && cmpVersion(latestVersion, FW_VERSION) > 0;
}

static void checkForUpdate() {
  if (WiFi.status() != WL_CONNECTED) return;
  updateStatus = "sprawdzanie";
  WiFiClientSecure client;
  client.setCACert(CA_ROOTS);   // weryfikacja certyfikatu serwera aktualizacji
  HTTPClient http;
  http.setTimeout(8000);
  if (http.begin(client, String(UPDATE_URL) + "manifest.json")) {
    int code = http.GET();
    if (code == 200) {
      JsonDocument d;
      if (!deserializeJson(d, http.getString())) latestVersion = String((const char*)(d["version"] | ""));
      updateStatus = "";
    } else {
      updateStatus = String("blad sprawdzania (") + code + ")";
    }
    http.end();
  }
  Serial.printf("[ota] najnowsza wersja: %s\n", latestVersion.c_str());
  updateDirty = true;
}

static void scheduleRestart(uint32_t ms);

static void installUpdate() {
  if (WiFi.status() != WL_CONNECTED) return;
  updateStatus = "pobieranie";
  updateDirty = true;
  eyesShowMood(MOOD_SLEEP, 600000);
  WiFiClientSecure client;
  client.setCACert(CA_ROOTS);
  httpUpdate.rebootOnUpdate(false);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  t_httpUpdate_return r = httpUpdate.update(client, String(UPDATE_URL) + "firmware.bin");
  if (r == HTTP_UPDATE_OK) {
    updateStatus = "ok";
    eyesShowIcon(ICON_OK, 5000);
    scheduleRestart(2500);
  } else {
    updateStatus = String("blad: ") + httpUpdate.getLastErrorString();
    eyesShowMood(MOOD_SAD, 4000);
  }
  updateDirty = true;
}

// ---------------------------------------------------------------- MQTT

// wspólna część każdej encji HA: dostępność, urządzenie, publikacja na homeassistant/<typ>/<id>/<klucz>/config
static JsonDocument* discoDev = nullptr;
static void publishConfig(JsonDocument& d, const char* component, const char* key) {
  static char buf[1024];
  d["avty_t"] = topic("status");
  d["dev"] = *discoDev;
  size_t n = serializeJson(d, buf, sizeof(buf));
  String t = String("homeassistant/") + component + "/" + deviceId + "/" + key + "/config";
  mqtt.publish(t.c_str(), (const uint8_t*)buf, n, true);
}

static void publishDiscovery() {
  JsonDocument dev;
  dev["ids"][0] = deviceId;
  dev["name"] = "Panda";
  dev["mdl"] = "Animowane oczy GC9A01";
  dev["mf"] = "DIY";
  dev["sw"] = FW_VERSION;
  dev["cu"] = String("http://") + WiFi.localIP().toString();

  discoDev = &dev;

  {  // select: mina
    JsonDocument d;
    d["name"] = "Mina";
    d["uniq_id"] = deviceId + "_mina";
    d["obj_id"] = String(settings.baseTopic) + "_mina";
    d["cmd_t"] = topic("mina/set");
    d["stat_t"] = topic("mina/state");
    d["icon"] = "mdi:eye";
    for (int i = 0; i < MOOD_COUNT; i++) d["options"][i] = MOOD_IDS[i];
    publishConfig(d, "select", "mina");
  }
  {  // select: styl oczu
    JsonDocument d;
    d["name"] = "Styl oczu";
    d["uniq_id"] = deviceId + "_styl";
    d["obj_id"] = String(settings.baseTopic) + "_styl";
    d["cmd_t"] = topic("styl/set");
    d["stat_t"] = topic("styl/state");
    d["icon"] = "mdi:palette";
    for (int i = 0; i < STYLE_COUNT; i++) d["options"][i] = STYLE_IDS[i];
    publishConfig(d, "select", "styl");
  }
  {  // button: mrugnij
    JsonDocument d;
    d["name"] = "Mrugnij";
    d["uniq_id"] = deviceId + "_mrugnij";
    d["obj_id"] = String(settings.baseTopic) + "_mrugnij";
    d["cmd_t"] = topic("mrugnij");
    d["icon"] = "mdi:eye-refresh";
    publishConfig(d, "button", "mrugnij");
  }
  {  // switch: tryb świąteczny
    JsonDocument d;
    d["name"] = "Tryb świąteczny";
    d["uniq_id"] = deviceId + "_swieta";
    d["obj_id"] = String(settings.baseTopic) + "_tryb_swiateczny";
    d["cmd_t"] = topic("swieta/set");
    d["stat_t"] = topic("swieta/state");
    d["pl_on"] = "ON";
    d["pl_off"] = "OFF";
    d["icon"] = "mdi:pine-tree";
    publishConfig(d, "switch", "swieta");
  }
  {  // switch: tryb nocny
    JsonDocument d;
    d["name"] = "Tryb nocny";
    d["uniq_id"] = deviceId + "_noc";
    d["obj_id"] = String(settings.baseTopic) + "_tryb_nocny";
    d["cmd_t"] = topic("noc/set");
    d["stat_t"] = topic("noc/state");
    d["pl_on"] = "ON";
    d["pl_off"] = "OFF";
    d["icon"] = "mdi:weather-night";
    publishConfig(d, "switch", "noc");
  }
  {  // event: głaskanie
    JsonDocument d;
    d["name"] = "Głaskanie";
    d["uniq_id"] = deviceId + "_dotyk";
    d["obj_id"] = String(settings.baseTopic) + "_glaskanie";
    d["stat_t"] = topic("dotyk");
    d["evt_typ"][0] = "krotkie";
    d["evt_typ"][1] = "dlugie";
    d["icon"] = "mdi:hand-heart";
    publishConfig(d, "event", "dotyk");
  }
  {  // button: puść oczko
    JsonDocument d;
    d["name"] = "Puść oczko";
    d["uniq_id"] = deviceId + "_oczko";
    d["obj_id"] = String(settings.baseTopic) + "_oczko";
    d["cmd_t"] = topic("oczko");
    d["icon"] = "mdi:emoticon-wink-outline";
    publishConfig(d, "button", "oczko");
  }
  {  // update: firmware
    JsonDocument d;
    d["name"] = "Firmware";
    d["uniq_id"] = deviceId + "_firmware";
    d["obj_id"] = String(settings.baseTopic) + "_firmware";
    d["stat_t"] = topic("update/state");
    d["cmd_t"] = topic("update/install");
    d["pl_inst"] = "install";
    d["dev_cla"] = "firmware";
    d["title"] = "Panda firmware";
    d["rel_url"] = "https://github.com/feerris/panda-oczy";
    publishConfig(d, "update", "firmware");
  }
  {  // sensor: aktualnie widoczna mina (z chwilowymi)
    JsonDocument d;
    d["name"] = "Widoczna mina";
    d["uniq_id"] = deviceId + "_widoczna";
    d["obj_id"] = String(settings.baseTopic) + "_widoczna_mina";
    d["stat_t"] = topic("widoczna");
    d["icon"] = "mdi:emoticon-outline";
    publishConfig(d, "sensor", "widoczna");
  }
}

static void onMqttMessage(char* t, byte* payload, unsigned int len) {
  String tp(t);
  if (tp == topic("obrazek")) {              // własny obrazek (retained); pusta wiadomość usuwa
    if (len == 0) { eyesSetCustomImage(nullptr, 0); return; }
    uint8_t* img = (uint8_t*)ps_malloc(OBR_BYTES);
    if (!img) img = (uint8_t*)malloc(OBR_BYTES);
    uint32_t rgb = 0;
    bool ok = img && obrazekDecode((const char*)payload, len, img, rgb);
    if (ok) eyesSetCustomImage(img, rgb);
    else free(img);
    mqtt.publish(topic("obrazek/state").c_str(), ok ? "ok" : "blad", true);
    return;
  }
  String msg;
  msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();

  if (tp == topic("mina/set")) {
    int m = moodFromId(msg.c_str());
    if (m >= 0) { eyesSetBaseMood((Mood)m); moodDirty = true; }
  } else if (tp == topic("styl/set")) {
    int s = styleFromId(msg.c_str());
    if (s >= 0 && s != settings.eyeStyle) {
      switchStyle(s);
      settingsSave();
    }
    styleDirty = true;
  } else if (tp == topic("mrugnij")) {
    eyesBlink();
  } else if (tp == topic("swieta/set")) {
    bool on = msg.equalsIgnoreCase("ON") || msg == "1" || msg.equalsIgnoreCase("true");
    if (on != settings.xmas) { settings.xmas = on; settingsSave(); }
    xmasDirty = true;
  } else if (tp == topic("noc/set")) {
    bool on = msg.equalsIgnoreCase("ON") || msg == "1" || msg.equalsIgnoreCase("true");
    if (on != settings.nightOn) { settings.nightOn = on; settingsSave(); }
    nightDirty = true;
  } else if (tp == topic("zegar")) {
    int secs = msg.toInt();
    eyesShowClock((uint32_t)(secs > 0 ? secs : settings.clockSecs) * 1000UL);
  } else if (tp == topic("odliczanie")) {
    // {"dni":142,"sekundy":10}  albo  142
    JsonDocument d;
    int days = -1; float secs = 10;
    if (!deserializeJson(d, msg) && d.is<JsonObject>()) { days = d["dni"] | -1; secs = d["sekundy"] | 10.0f; }
    else if (msg.length() && isdigit((unsigned char)msg[0])) days = msg.toInt();
    eyesShowCountdown(days, (uint32_t)(max(secs, 2.0f) * 1000));
  } else if (tp == topic("druk")) {
    // {"pct":63,"min":72,"kolor":"#F26B3A"}
    JsonDocument d;
    if (!deserializeJson(d, msg) && d.is<JsonObject>()) {
      uint32_t col = 0;
      if (d["kolor"].is<const char*>()) hexToColor(d["kolor"], col);
      if (d["pct"].is<int>()) eyesSetProgress(d["pct"]);
      eyesSetPrintInfo(d["min"] | -1, col);
    }
  } else if (tp == topic("moc")) {
    // 245  albo  {"w":245,"ftp":260}
    JsonDocument d;
    if (!deserializeJson(d, msg) && d.is<JsonObject>()) eyesSetPower(d["w"] | 0, d["ftp"] | 0);
    else eyesSetPower(msg.toInt(), 0);
  } else if (tp == topic("postep")) {
    // 0..100 albo "koniec"
    if (msg.length() && isdigit((unsigned char)msg[0])) eyesSetProgress(msg.toInt());
    else eyesSetProgress(-1);
  } else if (tp == topic("update/install")) {
    updateInstallReq = true;
  } else if (tp == topic("ikona")) {
    // "pralka" albo {"ikona":"pralka","sekundy":8}
    JsonDocument d;
    String id = msg;
    float secs = 8;
    if (!deserializeJson(d, msg) && d.is<JsonObject>()) {
      id = String((const char*)(d["ikona"] | ""));
      secs = d["sekundy"] | 8.0f;
    }
    int ic = iconFromId(id.c_str());
    if (ic >= 0) eyesShowIcon(ic, (uint32_t)(max(secs, 1.0f) * 1000));
  } else if (tp == topic("oczko")) {
    eyesWink();
  } else if (tp == topic("spojrz")) {
    float x, y, secs;
    if (parseLook(msg, x, y, secs)) eyesLookAt(x, y, (uint32_t)(max(secs, 0.3f) * 1000));
  } else if (tp == topic("zdarzenie")) {
    // {"mina":"szczesliwa","sekundy":5}  albo samo "szczesliwa"
    JsonDocument d;
    String id = msg;
    float secs = 5;
    if (!deserializeJson(d, msg) && d.is<JsonObject>()) {
      id = d["mina"] | "";
      secs = d["sekundy"] | 5.0f;
    }
    int m = moodFromId(id.c_str());
    if (m >= 0) eyesShowMood((Mood)m, (uint32_t)(max(secs, 0.5f) * 1000));
  }
}

static void mqttLoop() {
  if (mqttReconfigure) {
    mqttReconfigure = false;
    if (mqtt.connected()) mqtt.disconnect();
    nextMqttTry = 0;
  }
  if (settings.mqttHost[0] == 0 || WiFi.status() != WL_CONNECTED) return;

  if (!mqtt.connected()) {
    if (millis() < nextMqttTry) return;
    nextMqttTry = millis() + 10000;
    mqtt.setServer(settings.mqttHost, settings.mqttPort);
    String will = topic("status");
    bool ok = mqtt.connect(deviceId.c_str(),
                           settings.mqttUser[0] ? settings.mqttUser : nullptr,
                           settings.mqttPass[0] ? settings.mqttPass : nullptr,
                           will.c_str(), 1, true, "offline");
    if (!ok) {
      Serial.printf("[mqtt] brak polaczenia (stan %d)\n", mqtt.state());
      return;
    }
    Serial.println("[mqtt] polaczono");
    static const char* const SUBS[] = {
      "mina/set", "mrugnij", "styl/set", "oczko", "spojrz", "ikona", "swieta/set", "postep", "noc/set", "moc", "druk", "odliczanie", "zegar", "update/install", "zdarzenie", "obrazek"
    };
    for (const char* t : SUBS) mqtt.subscribe(topic(t).c_str());
    nightDirty = true;
    xmasDirty = true;
    updateDirty = true;
    styleDirty = true;
    publishDiscovery();
    // "online" dopiero po subskrypcjach, żeby komendy wysłane przez HA na powitanie nie przepadły
    mqtt.publish(will.c_str(), "online", true);
    lastPublishedMood = -1;
    moodDirty = true;
  }
  mqtt.loop();

  static int lastVisible = -1;
  int base = eyesBaseMood();
  int vis = eyesCurrentMood();
  if (moodDirty || base != lastPublishedMood) {
    moodDirty = false;
    lastPublishedMood = base;
    mqtt.publish(topic("mina/state").c_str(), MOOD_IDS[base], true);
  }
  if (xmasDirty) {
    xmasDirty = false;
    mqtt.publish(topic("swieta/state").c_str(), settings.xmas ? "ON" : "OFF", true);
  }
  if (nightDirty) {
    nightDirty = false;
    mqtt.publish(topic("noc/state").c_str(), settings.nightOn ? "ON" : "OFF", true);
  }
  if (touchEvt) {
    const char* ev = touchEvt == 2 ? "{\"event_type\":\"dlugie\"}" : "{\"event_type\":\"krotkie\"}";
    touchEvt = 0;
    mqtt.publish(topic("dotyk").c_str(), ev, false);
  }
  if (updateDirty) {
    updateDirty = false;
    JsonDocument u;
    u["installed_version"] = FW_VERSION;
    u["latest_version"] = latestVersion.length() ? latestVersion : String(FW_VERSION);
    u["in_progress"] = updateStatus == "pobieranie";
    String out;
    serializeJson(u, out);
    mqtt.publish(topic("update/state").c_str(), out.c_str(), true);
  }
  if (styleDirty) {
    styleDirty = false;
    mqtt.publish(topic("styl/state").c_str(), STYLE_IDS[settings.eyeStyle], true);
  }
  if (vis != lastVisible) {
    lastVisible = vis;
    mqtt.publish(topic("widoczna").c_str(), MOOD_IDS[vis], true);
  }
}

// ---------------------------------------------------------------- HTTP

static void sendState() {
  JsonDocument d;
  d["fw"] = FW_VERSION;
  d["mina"] = MOOD_IDS[eyesBaseMood()];
  d["widoczna"] = MOOD_IDS[eyesCurrentMood()];
  bool lite = server.hasArg("lite");          // odświeżanie co kilka sekund: bez stałych list
  for (int i = 0; !lite && i < MOOD_COUNT; i++) {
    d["miny"][i]["id"] = MOOD_IDS[i];
    d["miny"][i]["nazwa"] = MOOD_NAMES[i];
  }
  for (int i = 0; !lite && i < STYLE_COUNT; i++) {
    d["style"][i]["id"] = STYLE_IDS[i];
    d["style"][i]["nazwa"] = STYLE_NAMES[i];
  }
  JsonObject c = d["cfg"].to<JsonObject>();
  c["style"] = STYLE_IDS[settings.eyeStyle];
  c["iris"] = colorToHex(settings.irisColor);
  c["pupil"] = colorToHex(settings.pupilColor);
  c["bg"] = colorToHex(settings.bgColor);
  c["heart"] = colorToHex(settings.heartColor);
  c["star"] = colorToHex(settings.starColor);
  { JsonArray si = c["styleIris"].to<JsonArray>(); settings.styleIris[settings.eyeStyle] = settings.irisColor; for (int i = 0; i < STYLE_COUNT; i++) si.add(colorToHex(settings.styleIris[i])); }
  c["irisSize"] = settings.irisSize;
  c["pupilSize"] = settings.pupilSize;
  c["blinkEvery"] = settings.blinkEvery;
  c["lookAmount"] = settings.lookAmount;
  c["rotLeft"] = settings.rotLeft;
  c["rotRight"] = settings.rotRight;
  c["defaultMood"] = MOOD_IDS[settings.defaultMood];
  c["blush"] = settings.blush;
  c["quirks"] = settings.quirks;
  c["xmas"] = settings.xmas;
  c["nightOn"] = settings.nightOn;
  c["nightFrom"] = settings.nightFrom;
  c["nightTo"] = settings.nightTo;
  c["touchOn"] = settings.touchOn;
  c["autoUpdate"] = settings.autoUpdate;
  c["spiFast"] = settings.spiFast;
  d["fps"] = (int)(fpsNow + 0.5f);
  c["touchSens"] = settings.touchSens;
  c["clockOn"] = settings.clockOn;
  c["clockEvery"] = settings.clockEvery;
  c["clockSecs"] = settings.clockSecs;
  c["clockStyle"] = settings.clockStyle;
  c["clockSwap"] = settings.clockSwap;
  d["noc"] = eyesAsleep();

  for (int i = 0; !lite && i < ICON_COUNT; i++) {
    d["ikony"][i]["id"] = ICON_IDS[i];
    d["ikony"][i]["nazwa"] = ICON_NAMES[i];
  }
  JsonObject up = d["update"].to<JsonObject>();
  up["latest"] = latestVersion;
  up["available"] = updateAvailable();
  up["status"] = updateStatus;

  JsonObject n = d["net"].to<JsonObject>();
  n["hostname"] = settings.hostname;
  n["mqttHost"] = settings.mqttHost;
  n["mqttPort"] = settings.mqttPort;
  n["mqttUser"] = settings.mqttUser;
  n["mqttPassSet"] = settings.mqttPass[0] != 0;
  n["baseTopic"] = settings.baseTopic;
  n["panelPassSet"] = settings.panelPass[0] != 0;
  n["mqttConnected"] = mqtt.connected();
  n["ip"] = WiFi.localIP().toString();
  n["ssid"] = WiFi.SSID();
  n["rssi"] = WiFi.RSSI();
  n["uptime"] = millis() / 1000;

  String out;
  serializeJson(d, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

static uint8_t clampU8(int v, int lo, int hi) { return (uint8_t)constrain(v, lo, hi); }

static void handleConfig() {
  if (!checkAuth()) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) {
    server.send(400, "text/plain", "Zly JSON");
    return;
  }
  uint32_t col;
  if (d["style"].is<const char*>()) {
    int s = styleFromId(d["style"]);
    if (s >= 0 && s != settings.eyeStyle) {
      switchStyle(s);         // każdy styl pamięta swój kolor tęczówki
      styleDirty = true;
    }
  }
  if (d["iris"].is<const char*>()  && hexToColor(d["iris"], col))  settings.irisColor = col;
  if (d["pupil"].is<const char*>() && hexToColor(d["pupil"], col)) settings.pupilColor = col;
  if (d["bg"].is<const char*>()    && hexToColor(d["bg"], col))    settings.bgColor = col;
  if (d["heart"].is<const char*>() && hexToColor(d["heart"], col)) settings.heartColor = col;
  if (d["star"].is<const char*>()  && hexToColor(d["star"], col))  settings.starColor = col;
  if (d["irisSize"].is<int>())   settings.irisSize = clampU8(d["irisSize"], 60, 115);
  if (d["pupilSize"].is<int>())  settings.pupilSize = clampU8(d["pupilSize"], 20, 90);
  if (d["blinkEvery"].is<int>()) settings.blinkEvery = clampU8(d["blinkEvery"], 1, 30);
  if (d["lookAmount"].is<int>()) settings.lookAmount = clampU8(d["lookAmount"], 0, 100);
  if (d["blush"].is<bool>())     settings.blush = d["blush"];
  if (d["quirks"].is<int>())     settings.quirks = clampU8(d["quirks"], 0, 100);
  if (d["xmas"].is<bool>())      { settings.xmas = d["xmas"]; xmasDirty = true; }
  if (d["nightOn"].is<bool>())   { settings.nightOn = d["nightOn"]; nightDirty = true; }
  if (d["nightFrom"].is<int>())  settings.nightFrom = clampU8(d["nightFrom"], 0, 23);
  if (d["nightTo"].is<int>())    settings.nightTo = clampU8(d["nightTo"], 0, 23);
  if (d["autoUpdate"].is<bool>()) settings.autoUpdate = d["autoUpdate"];
  bool spiChanged = false;
  if (d["spiFast"].is<bool>() && (bool)d["spiFast"] != settings.spiFast) { settings.spiFast = d["spiFast"]; spiChanged = true; }
  if (d["touchOn"].is<bool>())   settings.touchOn = d["touchOn"];
  if (d["touchSens"].is<int>())  settings.touchSens = clampU8(d["touchSens"], 0, 100);
  if (d["clockOn"].is<bool>())   settings.clockOn = d["clockOn"];
  if (d["clockEvery"].is<int>()) settings.clockEvery = clampU8(d["clockEvery"], 1, 60);
  if (d["clockSecs"].is<int>())  settings.clockSecs = clampU8(d["clockSecs"], 3, 30);
  if (d["clockStyle"].is<int>() && (int)d["clockStyle"] != settings.clockStyle) {
    settings.clockStyle = clampU8(d["clockStyle"], 0, CLOCK_STYLE_COUNT - 1);
    eyesShowClock(settings.clockSecs * 1000UL);   // podgląd nowego wyglądu
  }
  if (d["clockSwap"].is<bool>()) settings.clockSwap = d["clockSwap"];
  bool rot = false;
  if (d["rotLeft"].is<int>())  { settings.rotLeft = clampU8(d["rotLeft"], 0, 3); rot = true; }
  if (d["rotRight"].is<int>()) { settings.rotRight = clampU8(d["rotRight"], 0, 3); rot = true; }
  if (rot) eyesRequestRotation();
  if (d["defaultMood"].is<const char*>()) {
    int m = moodFromId(d["defaultMood"]);
    if (m >= 0) settings.defaultMood = m;
  }

  // sieć
  bool mqttChanged = false;
  if (d["mqttHost"].is<const char*>()) { strlcpy(settings.mqttHost, d["mqttHost"], sizeof(settings.mqttHost)); mqttChanged = true; }
  if (d["mqttPort"].is<int>())         { settings.mqttPort = constrain((int)d["mqttPort"], 1, 65535); mqttChanged = true; }
  if (d["mqttUser"].is<const char*>()) { strlcpy(settings.mqttUser, d["mqttUser"], sizeof(settings.mqttUser)); mqttChanged = true; }
  if (d["mqttPass"].is<const char*>() && strlen(d["mqttPass"]) > 0) {
    strlcpy(settings.mqttPass, d["mqttPass"], sizeof(settings.mqttPass)); mqttChanged = true;
  }
  if (d["mqttPassClear"] == true) { settings.mqttPass[0] = 0; mqttChanged = true; }
  if (d["baseTopic"].is<const char*>() && strlen(d["baseTopic"]) > 0) {
    strlcpy(settings.baseTopic, d["baseTopic"], sizeof(settings.baseTopic)); mqttChanged = true;
  }
  bool hostChanged = false;
  if (d["hostname"].is<const char*>() && strlen(d["hostname"]) > 0 &&
      strcmp(settings.hostname, d["hostname"]) != 0) {
    strlcpy(settings.hostname, d["hostname"], sizeof(settings.hostname)); hostChanged = true;
  }
  if (d["panelPass"].is<const char*>() && strlen(d["panelPass"]) > 0) {
    strlcpy(settings.panelPass, d["panelPass"], sizeof(settings.panelPass));
  }
  if (d["panelPassClear"] == true) settings.panelPass[0] = 0;

  if (d["save"] == true) settingsSave();
  if (mqttChanged) mqttReconfigure = true;

  server.send(200, "application/json", hostChanged ? "{\"ok\":true,\"restart\":true}" : "{\"ok\":true}");
  if (hostChanged && d["save"] == true) scheduleRestart(800);
  if (spiChanged) { settingsSave(); scheduleRestart(800); }   // szybkość SPI działa od startu
}

static void handleMood() {
  if (!checkAuth()) return;
  int m = moodFromId(server.arg("m").c_str());
  if (m < 0) { server.send(400, "text/plain", "Nieznana mina"); return; }
  float s = server.hasArg("s") ? server.arg("s").toFloat() : 0;
  eyesWake(30000);
  if (s > 0) eyesShowMood((Mood)m, (uint32_t)(s * 1000));
  else { eyesSetBaseMood((Mood)m); moodDirty = true; }
  server.send(200, "application/json", "{\"ok\":true}");
}

static void setupRoutes() {
  server.on("/", HTTP_GET, []() {
    if (!checkAuth()) return;
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });
  // ikony i manifest bez hasła: iPhone pobiera je bez logowania przy dodawaniu do ekranu początkowego
  auto sendPng = [](const uint8_t* data, size_t len) {
    server.sendHeader("Cache-Control", "public, max-age=604800");
    server.send_P(200, "image/png", (const char*)data, len);
  };
  server.on("/apple-touch-icon.png", HTTP_GET, [sendPng]() { sendPng(ICON_180, ICON_180_LEN); });
  server.on("/apple-touch-icon-precomposed.png", HTTP_GET, [sendPng]() { sendPng(ICON_180, ICON_180_LEN); });
  server.on("/icon-192.png", HTTP_GET, [sendPng]() { sendPng(ICON_192, ICON_192_LEN); });
  server.on("/icon-512.png", HTTP_GET, [sendPng]() { sendPng(ICON_512, ICON_512_LEN); });
  server.on("/favicon.ico", HTTP_GET, [sendPng]() { sendPng(ICON_192, ICON_192_LEN); });
  server.on("/manifest.webmanifest", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.send_P(200, "application/manifest+json", MANIFEST_JSON);
  });
  server.on("/api/state", HTTP_GET, []() { if (checkAuth()) sendState(); });
  server.on("/api/config", HTTP_POST, handleConfig);
  server.on("/api/mood", HTTP_POST, handleMood);
  server.on("/api/clock", HTTP_POST, []() {
    if (!checkAuth()) return;
    eyesShowClock(settings.clockSecs * 1000UL);
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/blink", HTTP_POST, []() {
    if (!checkAuth()) return;
    eyesBlink();
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/wink", HTTP_POST, []() {
    if (!checkAuth()) return;
    eyesWink();
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/look", HTTP_POST, []() {
    if (!checkAuth()) return;
    float x, y, secs;
    if (!parseLook(server.arg("k"), x, y, secs)) { server.send(400, "text/plain", "Zly kierunek"); return; }
    if (server.hasArg("s")) secs = server.arg("s").toFloat();
    eyesWake(15000);
    eyesLookAt(x, y, (uint32_t)(max(secs, 0.3f) * 1000));
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/touch", HTTP_GET, []() {
    if (!checkAuth()) return;
    char b[96];
    snprintf(b, sizeof(b), "{\"on\":%s,\"raw\":%u,\"base\":%u,\"thr\":%u,\"touch\":%s}",
             settings.touchOn ? "true" : "false", (unsigned)touchRaw, (unsigned)touchBase, (unsigned)touchThr,
             touchActive ? "true" : "false");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", b);
  });
  server.on("/api/icon", HTTP_POST, []() {
    if (!checkAuth()) return;
    int ic = iconFromId(server.arg("i").c_str());
    if (ic < 0) { server.send(400, "text/plain", "Nieznana ikona"); return; }
    float s = server.hasArg("s") ? server.arg("s").toFloat() : 8;
    eyesShowIcon(ic, (uint32_t)(max(s, 1.0f) * 1000));
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/update-check", HTTP_POST, []() {
    if (!checkAuth()) return;
    updateCheckReq = true;
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/update-install", HTTP_POST, []() {
    if (!checkAuth()) return;
    updateInstallReq = true;
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/restart", HTTP_POST, []() {
    if (!checkAuth()) return;
    server.send(200, "application/json", "{\"ok\":true}");
    scheduleRestart(500);
  });
  server.on("/api/wifi-reset", HTTP_POST, []() {
    if (!checkAuth()) return;
    server.send(200, "application/json", "{\"ok\":true}");
    delay(300);
    netResetWifi();
  });
  server.on("/api/factory-reset", HTTP_POST, []() {
    if (!checkAuth()) return;
    server.send(200, "application/json", "{\"ok\":true}");
    settingsFactoryReset();
    delay(300);
    netResetWifi();
  });

  // Aktualizacja firmware przez przeglądarkę (plik firmware.bin)
  server.on("/update", HTTP_GET, []() {
    if (!checkAuth()) return;
    server.send_P(200, "text/html; charset=utf-8", UPDATE_HTML);
  });
  server.on("/update", HTTP_POST,
    []() {
      if (!checkAuth()) return;
      bool ok = uploadAllowed && !Update.hasError();
      server.sendHeader("Connection", "close");
      server.send(ok ? 200 : 500, "text/plain; charset=utf-8",
                  ok ? "OK – restartuje..." : "Blad aktualizacji");
      if (ok) scheduleRestart(800);
    },
    []() {
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) {
        uploadAllowed = settings.panelPass[0] == 0 ||
                        server.authenticate("admin", settings.panelPass);
        if (!uploadAllowed) return;
        Serial.printf("[ota] %s\n", up.filename.c_str());
        eyesShowMood(MOOD_SLEEP, 600000);
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_WRITE) {
        if (uploadAllowed && Update.write(up.buf, up.currentSize) != up.currentSize)
          Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_END) {
        if (uploadAllowed && !Update.end(true)) Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
      }
    });

  server.onNotFound([]() { server.send(404, "text/plain", "Nie ma takiej strony"); });
}

// ---------------------------------------------------------------- zadanie sieciowe

static void netTask(void*) {
  for (;;) {
    server.handleClient();
    mqttLoop();
    if (updateCheckReq || (int32_t)(millis() - nextUpdateCheck) >= 0) {
      updateCheckReq = false;
      nextUpdateCheck = millis() + 12UL * 3600UL * 1000UL;   // co 12 h
      checkForUpdate();
    }
    {  // automatyczna aktualizacja w nocy: sprawdź o 2:50, zainstaluj o 3:00
      static int lastDay = -1;
      struct tm t;
      if (settings.autoUpdate && getLocalTime(&t, 0)) {
        if (t.tm_hour == 2 && t.tm_min >= 50 && t.tm_yday != lastDay && (int32_t)(nextUpdateCheck - millis()) > 3600000) {
          nextUpdateCheck = millis();     // świeże sprawdzenie tuż przed instalacją
        }
        if (t.tm_hour == 3 && t.tm_yday != lastDay) {
          lastDay = t.tm_yday;
          if (updateAvailable()) updateInstallReq = true;
        }
      }
    }
    if (updateInstallReq) {
      updateInstallReq = false;
      installUpdate();
    }
    if (restartPending && (int32_t)(millis() - restartAt) >= 0) {
      if (mqtt.connected()) {
        mqtt.publish(topic("status").c_str(), "offline", true);
        mqtt.disconnect();
      }
      delay(100);
      ESP.restart();
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// ---------------------------------------------------------------- start

void netBegin() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char idbuf[20];
  snprintf(idbuf, sizeof(idbuf), "panda_%02x%02x%02x", mac[3], mac[4], mac[5]);
  deviceId = idbuf;

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(settings.hostname);

  WiFiManager wm;
  char portStr[8];
  snprintf(portStr, sizeof(portStr), "%u", settings.mqttPort);
  WiFiManagerParameter pHdr("<hr><b>Panel i MQTT (mozesz uzupelnic pozniej w panelu)</b>");
  WiFiManagerParameter pPanel("ppass", "Haslo do panelu (login: admin)", settings.panelPass, 32, "type='password'");
  WiFiManagerParameter pHost("mhost", "MQTT host (np. IP Home Assistanta)", settings.mqttHost, 63);
  WiFiManagerParameter pPort("mport", "MQTT port", portStr, 6);
  WiFiManagerParameter pUser("muser", "MQTT uzytkownik", settings.mqttUser, 32);
  WiFiManagerParameter pPass("mpass", "MQTT haslo", "", 64, "type='password'");
  wm.addParameter(&pHdr);
  wm.addParameter(&pPanel);
  wm.addParameter(&pHost);
  wm.addParameter(&pPort);
  wm.addParameter(&pUser);
  wm.addParameter(&pPass);

  wm.setSaveParamsCallback([&]() {
    if (strlen(pPanel.getValue())) strlcpy(settings.panelPass, pPanel.getValue(), sizeof(settings.panelPass));
    strlcpy(settings.mqttHost, pHost.getValue(), sizeof(settings.mqttHost));
    settings.mqttPort = atoi(pPort.getValue()) > 0 ? atoi(pPort.getValue()) : 1883;
    strlcpy(settings.mqttUser, pUser.getValue(), sizeof(settings.mqttUser));
    if (strlen(pPass.getValue())) strlcpy(settings.mqttPass, pPass.getValue(), sizeof(settings.mqttPass));
    settingsSave();
  });
  wm.setAPCallback([](WiFiManager*) {
    eyesShowMessage("Wi-Fi: Panda-Setup", "Polacz sie i otworz", "192.168.4.1");
  });
  wm.setTitle("Panda");
  wm.setConnectTimeout(20);
  wm.setConfigPortalTimeout(300);  // po 5 min działa dalej bez sieci

  eyesShowMessage("Panda", "Laczenie z Wi-Fi...");
  bool ok = wm.autoConnect("Panda-Setup");

  if (ok) {
    Serial.printf("[wifi] polaczono, IP %s\n", WiFi.localIP().toString().c_str());
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");   // czas dla trybu nocnego
    MDNS.begin(settings.hostname);
    MDNS.addService("http", "tcp", 80);


    setupRoutes();
    server.begin();

    mqtt.setBufferSize(8192);
    mqtt.setKeepAlive(30);
    mqtt.setCallback(onMqttMessage);

    String ip = WiFi.localIP().toString();
    String host = String(settings.hostname) + ".local";
    eyesShowMessage("Panda gotowa", host.c_str(), ip.c_str());
    delay(2500);

    xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 1, nullptr, 0);
  } else {
    Serial.println("[wifi] brak sieci – oczy dzialaja offline");
    eyesShowMessage("Bez Wi-Fi", "Oczy dzialaja offline", "BOOT 5 s = konfiguracja");
    delay(2500);
  }
}
