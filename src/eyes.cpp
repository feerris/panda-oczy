#include "eyes.h"
#include <TFT_eSPI.h>
#include <time.h>
#include "obrazek.h"

#ifndef PIN_CS_LEFT
#define PIN_CS_LEFT 10
#endif
#ifndef PIN_CS_RIGHT
#define PIN_CS_RIGHT 7
#endif

static TFT_eSPI tft;
static TFT_eSprite spr(&tft);
static const int CS_PINS[2] = {PIN_CS_LEFT, PIN_CS_RIGHT};
static const int W = 240, H = 240, CX = 120, CY = 120;

// ---------- stan współdzielony z zadaniem sieciowym ----------
static volatile int      pendingBase = -1;
static volatile int      pendingTemp = -1;
static volatile uint32_t pendingTempMs = 0;
static volatile bool     pendingBlink = false;
static volatile bool     pendingRotation = true;
static volatile uint8_t  baseMoodPub = MOOD_NORMAL;
static volatile uint8_t  curMoodPub = MOOD_NORMAL;

// ---------- stan animacji (tylko pętla rysująca) ----------
static Mood     baseMood = MOOD_NORMAL;
static Mood     tempMood = MOOD_NORMAL;
static bool     tempActive = false;
static uint32_t tempUntil = 0;
static Mood     lastShown = MOOD_COUNT;
static uint32_t moodStart = 0;

static float    lookX = 0, lookY = 0, tgtX = 0, tgtY = 0;

// spojrzenie na komendę (np. czujnik ruchu z HA)
static volatile bool     pendingLook = false;
static volatile float    pendingLookX = 0, pendingLookY = 0;
static volatile uint32_t pendingLookMs = 0;
static volatile bool     pendingWink = false;
static bool     lookOv = false;
static float    lookOvX = 0, lookOvY = 0;
static uint32_t lookOvUntil = 0;
static float    eyeAdjX = 0;   // przesunięcie pojedynczego oka (zez)

// ikony zdarzeń
static volatile int      pendingIcon = -1;
static volatile uint32_t pendingIconMs = 0;
static int      curIcon = -1;
static uint32_t iconStart = 0, iconUntil = 0;

// własny obrazek: zadanie sieciowe podaje bufor, pętla rysująca go przejmuje
static portMUX_TYPE imgMux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t* pendingImg = nullptr;
static uint32_t pendingImgRGB = 0;
static volatile bool imgDirty = false;
static uint8_t* customImg = nullptr;
static uint32_t customImgRGB = 0;

// postęp (np. wydruku) jako pierścień
static volatile int      pendingProgress = -2;   // -2 = brak zmiany
static int      progressPct = -1;
static uint32_t progressUntil = 0;
static uint32_t nextPrintShow = 0, printSeqStart = 0;
static int      lastMilestone = 0;
static volatile int      printMinLeft = -1;
static volatile uint32_t printInfoAt = 0;
static volatile uint32_t filamentRGB = 0xF26B3A;
// odliczanie do startu
static volatile int      pendingCountdown = -1;
static volatile uint32_t pendingCountdownMs = 0;
static int      cdDays = 0;
static uint32_t cdStart = 0, cdUntil = 0;
// zegar
static volatile uint32_t pendingClockMs = 0;
static uint32_t clkStart = 0, clkUntil = 0;
static int      clkLastSlot = -1;

// tryb świąteczny: śnieg i co jakiś czas ikona
struct Flake { float x, y, v; uint8_t r; };
static Flake    flakes[2][18];
static bool     flakesInit = false;
static uint32_t lastFlakeMs = 0;
static uint32_t nextXmasIcon = 0;

// płynne przejścia (mrugnięcie przy zmianie miny/stylu, otwarcie oczu przy starcie)
static int      lastVisual = -1, prevVisual = -1;
static uint8_t  lastStyle = 255;
static uint32_t transStart = 0;
static uint16_t transDur = 0;
static bool     transOpenOnly = false;
static bool     firstFrame = true;

// "charakter": losowe wybryki
enum Quirk { Q_NONE, Q_WINK, Q_GLANCE, Q_CROSS, Q_SQUINT, Q_YAWN };
static Quirk    quirk = Q_NONE;
static uint32_t quirkStart = 0, quirkDur = 0, nextQuirk = 0;
static int      winkEye = 0;
static uint32_t nextSaccade = 0;
static uint32_t blinkStart = 0, nextBlink = 0;
static bool     blinking = false;
static bool     doubleBlink = false;
static uint32_t blinkDur = 180;

// tryb nocny
static volatile bool     nightNow = false;
static volatile bool     wakeReq = false;
static volatile uint32_t wakeReqMs = 0;
static volatile bool     asleepPub = false;
static uint32_t wakeUntil = 0, sleepSince = 0;
static bool     blackDrawn = false;

// moc z trenażera (styl Licznik)
static volatile int      powerW = 0, powerFtp = 220;
static volatile uint32_t powerAt = 0;

// ---------- pomocnicze ----------
static inline uint16_t c565(uint32_t rgb) {
  return tft.color565((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

static uint32_t mixRGB(uint32_t a, uint32_t b, float t) {
  int r = ((a >> 16) & 0xFF) * (1 - t) + ((b >> 16) & 0xFF) * t;
  int g = ((a >> 8) & 0xFF) * (1 - t) + ((b >> 8) & 0xFF) * t;
  int bl = (a & 0xFF) * (1 - t) + (b & 0xFF) * t;
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
}

static void selectEye(int i) {  // 0 = lewe, 1 = prawe, 2 = oba
  digitalWrite(CS_PINS[0], (i == 0 || i == 2) ? LOW : HIGH);
  digitalWrite(CS_PINS[1], (i == 1 || i == 2) ? LOW : HIGH);
}
static void deselect() {
  digitalWrite(CS_PINS[0], HIGH);
  digitalWrite(CS_PINS[1], HIGH);
}

static float frand(float a, float b) { return a + (b - a) * (random(0, 10001) / 10000.0f); }

// ---------- API ----------
void eyesSetBaseMood(Mood m) { if (m < MOOD_COUNT) { pendingBase = m; baseMoodPub = m; } }
void eyesSetNight(bool n) { nightNow = n; }
void eyesWake(uint32_t ms) { wakeReqMs = ms; wakeReq = true; }
bool eyesAsleep() { return asleepPub; }
void eyesShowMood(Mood m, uint32_t ms) {
  if (m >= MOOD_COUNT) return;
  eyesWake(ms + 2000);
  pendingTempMs = ms;
  pendingTemp = m;
}
void eyesBlink() { pendingBlink = true; eyesWake(15000); }
void eyesWink() { pendingWink = true; eyesWake(15000); }
void eyesSetProgress(int pct) { pendingProgress = pct < 0 ? -1 : (pct > 100 ? 100 : pct); }

void eyesShowIcon(int icon, uint32_t ms) {
  if (icon < 0 || icon >= ICON_COUNT) return;
  eyesWake(ms + 2000);
  pendingIconMs = ms;
  pendingIcon = icon;
}
void eyesSetCustomImage(uint8_t* img, uint32_t rgb) {
  portENTER_CRITICAL(&imgMux);
  uint8_t* old = pendingImg;      // poprzedni, którego pętla jeszcze nie odebrała
  pendingImg = img;
  pendingImgRGB = rgb;
  imgDirty = true;
  portEXIT_CRITICAL(&imgMux);
  free(old);
}
static void takeCustomImage() {
  if (!imgDirty) return;
  uint8_t* old = customImg;
  portENTER_CRITICAL(&imgMux);
  customImg = pendingImg;
  customImgRGB = pendingImgRGB;
  pendingImg = nullptr;
  imgDirty = false;
  portEXIT_CRITICAL(&imgMux);
  free(old);
}
void eyesLookAt(float x, float y, uint32_t ms) {
  pendingLookX = constrain(x, -1.0f, 1.0f);
  pendingLookY = constrain(y, -1.0f, 1.0f);
  pendingLookMs = ms;
  pendingLook = true;
}
void eyesRequestRotation() { pendingRotation = true; }
void eyesShowClock(uint32_t ms) { eyesWake(ms + 2000); pendingClockMs = ms; }
void eyesShowCountdown(int d, uint32_t ms) { if (d < 0) return; eyesWake(ms + 2000); pendingCountdownMs = ms; pendingCountdown = d; }
void eyesSetPrintInfo(int m, uint32_t rgb) { printMinLeft = m; printInfoAt = millis(); if (rgb) filamentRGB = rgb; }
void eyesSetPower(int w, int ftp) { powerW = max(w, 0); if (ftp > 50) powerFtp = ftp; powerAt = millis(); }
Mood eyesBaseMood() { return (Mood)baseMoodPub; }
Mood eyesCurrentMood() { return (Mood)curMoodPub; }

void eyesBegin() {
  pinMode(CS_PINS[0], OUTPUT);
  pinMode(CS_PINS[1], OUTPUT);
  // Inicjalizacja obu wyświetlaczy naraz (wspólny reset i te same komendy)
  selectEye(2);
  tft.init();
  tft.fillScreen(TFT_BLACK);
  deselect();

  spr.setColorDepth(16);
  spr.setAttribute(PSRAM_ENABLE, false);   // bufor w szybkim wewnętrznym RAM, nie w PSRAM (ok. 2x szybciej)
  if (!spr.createSprite(W, H)) {
    Serial.println("[oczy] Brak wewnętrznego RAM na bufor, używam PSRAM");
    spr.setAttribute(PSRAM_ENABLE, true);
  }
  if (!spr.created() && !spr.createSprite(W, H)) {
    Serial.println("[oczy] Brak pamięci na 16-bit sprite, przechodzę na 8-bit");
    spr.setColorDepth(8);
    spr.createSprite(W, H);
  }
  baseMood = (Mood)settings.defaultMood;
  baseMoodPub = baseMood;
  curMoodPub = baseMood;
  nextBlink = millis() + 2000;
}

void eyesShowMessage(const char* l1, const char* l2, const char* l3) {
  selectEye(2);
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  if (l1) tft.drawString(l1, CX, l3 ? 85 : 100, 4);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  if (l2) tft.drawString(l2, CX, l3 ? 125 : 140, 2);
  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  if (l3) tft.drawString(l3, CX, 155, 2);
  deselect();
  pendingRotation = true;  // przy powrocie do oczu przywróć obroty
}

static void applyRotation() {
  selectEye(0); tft.setRotation(settings.rotLeft & 3);  deselect();
  selectEye(1); tft.setRotation(settings.rotRight & 3); deselect();
}

// ---------- rysowanie ----------

// Powieki rysowane kolorem tła. open: 0..1, slant: >0 zła mina (wewnętrzny kącik niżej), <0 smutna
static void drawLids(bool right, float cx, float cy, float halfOpen, float slant, uint16_t bg,
                     bool flat = false) {
  const float curve = flat ? 0.0f : 1.0f / 380.0f;
  for (int x = 0; x < W; x++) {
    float dx = x - cx;
    float inner = right ? (CX - x) : (x - CX);  // dodatnie po stronie nosa
    float yTop = cy - halfOpen + dx * dx * curve + slant * inner;
    float yBot = cy + halfOpen - dx * dx * curve * 0.6f;
    if (yTop > 0) spr.drawFastVLine(x, 0, min((int)yTop, H), bg);
    if (yBot < H) {
      int y0 = max((int)yBot, 0);
      spr.drawFastVLine(x, y0, H - y0, bg);
    }
  }
}

// --- style gałki ocznej ---

// Kawaii: wielka błyszcząca źrenica z dwoma odblaskami
static void eyeKawaii(float cx, float cy, int R, int P, uint32_t irisRGB) {
  uint16_t iris = c565(irisRGB);
  uint16_t irisDark = c565(mixRGB(irisRGB, 0x000000, 0.45f));
  uint16_t irisLight = c565(mixRGB(irisRGB, 0xFFFFFF, 0.18f));
  spr.fillCircle(cx, cy, R, irisDark);
  spr.fillCircle(cx, cy, R - 6, iris);
  spr.fillCircle(cx, cy + R * 0.18f, R * 0.62f, irisLight);
  spr.fillCircle(cx, cy, P + 4, irisDark);
  spr.fillCircle(cx, cy, P, c565(settings.pupilColor));
  spr.fillCircle(cx - R * 0.36f, cy - R * 0.38f, max(6, (int)(R * 0.22f)), TFT_WHITE);
  spr.fillCircle(cx + R * 0.30f, cy + R * 0.28f, max(3, (int)(R * 0.09f)), TFT_WHITE);
}

// Promieniste "włókna" tęczówki
static void irisStreaks(float cx, float cy, float r0, float r1, int n, uint16_t col, float phase) {
  for (int i = 0; i < n; i++) {
    float a = phase + i * (2 * PI / n);
    float ca = cosf(a), sa = sinf(a);
    spr.drawLine(cx + ca * r0, cy + sa * r0, cx + ca * r1, cy + sa * r1, col);
  }
}

// Pionowa źrenica (kot, smok). halfW: połowa szerokości, halfH: połowa wysokości
static void slitPupil(float cx, float cy, float halfW, float halfH, uint16_t col) {
  if (halfW >= halfH * 0.9f) {            // mocno rozszerzona = prawie okrągła
    spr.fillCircle(cx, cy, halfH * 0.9f, col);
    return;
  }
  spr.fillEllipse(cx, cy, max(2, (int)halfW), (int)halfH, col);
  // zaostrzone końce
  spr.fillTriangle(cx - halfW * 0.6f, cy - halfH * 0.7f, cx + halfW * 0.6f, cy - halfH * 0.7f,
                   cx, cy - halfH * 1.08f, col);
  spr.fillTriangle(cx - halfW * 0.6f, cy + halfH * 0.7f, cx + halfW * 0.6f, cy + halfH * 0.7f,
                   cx, cy + halfH * 1.08f, col);
}

// Kot: zielono-żółta tęczówka z włóknami, pionowa źrenica
static void eyeCat(float cx, float cy, int R, int P, uint32_t irisRGB) {
  uint32_t outer = mixRGB(irisRGB, 0x000000, 0.55f);
  uint32_t inner = mixRGB(irisRGB, 0xFFE070, 0.45f);
  spr.fillCircle(cx, cy, R, c565(outer));
  spr.fillCircle(cx, cy, R - 7, c565(irisRGB));
  spr.fillCircle(cx, cy, R * 0.55f, c565(inner));
  irisStreaks(cx, cy, R * 0.3f, R * 0.92f, 36, c565(mixRGB(irisRGB, 0x000000, 0.25f)), 0);
  float halfW = P * 0.36f;                 // pupilSize/pupilScale steruje szerokością
  slitPupil(cx, cy, halfW, R * 0.86f, c565(settings.pupilColor));
  spr.fillCircle(cx - R * 0.4f, cy - R * 0.42f, max(5, (int)(R * 0.13f)), TFT_WHITE);
  spr.fillCircle(cx + R * 0.32f, cy + R * 0.36f, max(2, (int)(R * 0.05f)), TFT_WHITE);
}

// Wypełniony czworokąt jako dwa trójkąty
static void quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                 uint16_t col) {
  spr.fillTriangle(x0, y0, x1, y1, x2, y2, col);
  spr.fillTriangle(x0, y0, x2, y2, x3, y3, col);
}

// Robot: pierścień LED, obracające się segmenty, świecący rdzeń
static void eyeRobot(float cx, float cy, int R, int P, uint32_t irisRGB, float tm) {
  uint16_t bright = c565(irisRGB);
  uint16_t dim = c565(mixRGB(irisRGB, settings.bgColor, 0.7f));
  uint16_t mid = c565(mixRGB(irisRGB, settings.bgColor, 0.4f));
  uint16_t bg = c565(settings.bgColor);
  // zewnętrzny pierścień
  spr.fillCircle(cx, cy, R, bright);
  spr.fillCircle(cx, cy, R - 6, bg);
  spr.fillCircle(cx, cy, R - 12, dim);
  spr.fillCircle(cx, cy, R - 14, bg);
  // segmenty
  const int N = 12;
  float r0 = R * 0.58f, r1 = R * 0.78f, rot = tm * 0.6f;
  for (int i = 0; i < N; i++) {
    float a0 = rot + i * (2 * PI / N);
    float a1 = a0 + (2 * PI / N) * 0.62f;
    uint16_t col = (i % 3 == 0) ? bright : mid;
    quad(cx + cosf(a0) * r0, cy + sinf(a0) * r0, cx + cosf(a0) * r1, cy + sinf(a0) * r1,
         cx + cosf(a1) * r1, cy + sinf(a1) * r1, cx + cosf(a1) * r0, cy + sinf(a1) * r0, col);
  }
  // rdzeń (pulsuje)
  float core = P * 0.75f * (0.92f + 0.08f * sinf(tm * 4));
  spr.fillCircle(cx, cy, core, mid);
  spr.fillCircle(cx, cy, core * 0.72f, bright);
  spr.fillCircle(cx, cy, core * 0.3f, TFT_WHITE);
  // linia skanera
  float sy = cy - R * 0.5f + fmodf(tm * 60, R);
  spr.drawFastHLine(cx - R * 0.5f, sy, R, mid);
}

// Smok: ognista tęczówka z migoczącym żarem i wąską źrenicą
static void eyeDragon(float cx, float cy, int R, int P, uint32_t irisRGB, float tm) {
  float flick = 0.85f + 0.15f * sinf(tm * 9) * sinf(tm * 3.7f);
  uint32_t outer = mixRGB(irisRGB, 0x400000, 0.6f);
  uint32_t mid = mixRGB(irisRGB, 0x000000, 1.0f - flick);
  uint32_t core = mixRGB(irisRGB, 0xFFE600, 0.65f);
  spr.fillCircle(cx, cy, R, c565(outer));
  spr.fillCircle(cx, cy, R - 8, c565(mid));
  spr.fillCircle(cx, cy, R * 0.5f, c565(mixRGB(core, irisRGB, 1.0f - flick)));
  irisStreaks(cx, cy, R * 0.25f, R * 0.95f, 28, c565(mixRGB(irisRGB, 0x200000, 0.5f)), tm * 0.05f);
  // iskry żaru
  for (int i = 0; i < 10; i++) {
    float a = frand(0, 2 * PI), rr = frand(R * 0.35f, R * 0.9f);
    spr.fillCircle(cx + cosf(a) * rr, cy + sinf(a) * rr, 2, c565(core));
  }
  float halfW = P * 0.26f;
  slitPupil(cx, cy, halfW, R * 0.9f, c565(settings.pupilColor));
  spr.fillCircle(cx - R * 0.38f, cy - R * 0.45f, max(4, (int)(R * 0.08f)), TFT_WHITE);
}


// Sowa: bursztynowa tęczówka w grubej ciemnej obwódce, duża okrągła źrenica
static void eyeOwl(float cx, float cy, int R, int P, uint32_t irisRGB) {
  uint16_t rim = c565(mixRGB(irisRGB, 0x1A0E00, 0.82f));
  spr.fillCircle(cx, cy, R, rim);
  spr.fillCircle(cx, cy, R - 10, c565(mixRGB(irisRGB, 0x5A2800, 0.35f)));
  spr.fillCircle(cx, cy, R - 16, c565(irisRGB));
  spr.fillCircle(cx, cy, R * 0.62f, c565(mixRGB(irisRGB, 0xFFF0A0, 0.35f)));
  irisStreaks(cx, cy, R * 0.4f, R - 16, 48, c565(mixRGB(irisRGB, 0x5A2800, 0.3f)), 0);
  int pp = max(P, (int)(R * 0.42f));
  spr.fillCircle(cx, cy, pp + 3, c565(mixRGB(irisRGB, 0x000000, 0.6f)));
  spr.fillCircle(cx, cy, pp, c565(settings.pupilColor));
  spr.fillCircle(cx - R * 0.32f, cy - R * 0.36f, max(7, (int)(R * 0.17f)), TFT_WHITE);
  spr.fillCircle(cx - R * 0.12f, cy - R * 0.18f, max(3, (int)(R * 0.06f)), TFT_WHITE);
}

// prosty skrót dla stałych pozycji gwiazd
static float hash01(int i) { uint32_t x = i * 2654435761u; x ^= x >> 13; x *= 0x5bd1e995; x ^= x >> 15; return (x & 0xFFFF) / 65535.0f; }

// Galaktyka: mgławica w kolorze tęczówki, wirujące migoczące gwiazdy wokół źrenicy
static void eyeGalaxy(float cx, float cy, int R, int P, uint32_t irisRGB, float tm) {
  uint32_t deep = mixRGB(irisRGB, 0x05051A, 0.82f);
  spr.fillCircle(cx, cy, R, c565(deep));
  // obłoki mgławicy: kilka miękkich plam krążących powoli
  const uint32_t tints[3] = {irisRGB, mixRGB(irisRGB, 0xFF4FA3, 0.55f), mixRGB(irisRGB, 0x35D0FF, 0.55f)};
  for (int i = 0; i < 6; i++) {
    float a = tm * (0.12f + 0.03f * i) + i * 1.05f;
    float rr = R * (0.35f + 0.08f * (i % 3));
    float bx = cx + cosf(a) * rr * 0.8f, by = cy + sinf(a) * rr * 0.8f;
    int br = R * (0.42f - 0.03f * (i % 3));
    uint32_t t = tints[i % 3];
    spr.fillCircle(bx, by, br, c565(mixRGB(t, deep, 0.62f)));
    spr.fillCircle(bx, by, br * 0.6f, c565(mixRGB(t, deep, 0.4f)));
  }
  // ciemna obwódka, żeby oko miało krawędź
  spr.drawCircle(cx, cy, R, c565(mixRGB(irisRGB, 0x000000, 0.5f)));
  spr.drawCircle(cx, cy, R - 1, c565(mixRGB(irisRGB, 0x000000, 0.5f)));
  // gwiazdy
  for (int i = 0; i < 34; i++) {
    float a = hash01(i) * 2 * PI + tm * 0.25f * (0.6f + hash01(i + 99));
    float rr = (P + 6) + hash01(i + 7) * (R - P - 10);
    float tw = 0.5f + 0.5f * sinf(tm * (1.5f + hash01(i + 3) * 3) + i);
    uint16_t c = c565(mixRGB(0xFFFFFF, deep, 1.0f - tw));
    float sx = cx + cosf(a) * rr, sy = cy + sinf(a) * rr;
    if (hash01(i + 50) > 0.85f) { spr.drawFastHLine(sx - 3, sy, 7, c); spr.drawFastVLine(sx, sy - 3, 7, c); }
    else spr.fillCircle(sx, sy, hash01(i + 21) > 0.6f ? 2 : 1, c);
  }
  // źrenica z poświatą
  spr.fillCircle(cx, cy, P + 5, c565(mixRGB(irisRGB, 0xFFFFFF, 0.25f)));
  spr.fillCircle(cx, cy, P + 2, c565(mixRGB(irisRGB, 0x000000, 0.3f)));
  spr.fillCircle(cx, cy, P, c565(settings.pupilColor));
  spr.fillCircle(cx - R * 0.34f, cy - R * 0.36f, max(5, (int)(R * 0.11f)), TFT_WHITE);
}

// Pixel: oko z kwadratowych pikseli jak w grze 8-bit
static void eyePixel(float cx, float cy, int R, int P, uint32_t irisRGB) {
  const int S = 12;
  cx = roundf(cx / S) * S; cy = roundf(cy / S) * S;
  uint16_t dark = c565(mixRGB(irisRGB, 0x000000, 0.5f)), iris = c565(irisRGB),
           light = c565(mixRGB(irisRGB, 0xFFFFFF, 0.35f)), pupil = c565(settings.pupilColor);
  int n = R / S + 1;
  for (int gy = -n; gy <= n; gy++) {
    for (int gx = -n; gx <= n; gx++) {
      float d = sqrtf((gx + 0.5f) * (gx + 0.5f) + (gy + 0.5f) * (gy + 0.5f)) * S;
      if (d > R) continue;
      uint16_t c = d > R - S ? dark : (gy > n / 3 && d < R - S ? light : iris);
      if (d < P) c = pupil;
      spr.fillRect(cx + gx * S, cy + gy * S, S - 1, S - 1, c);
    }
  }
  int hx = cx - (R / S / 2) * S, hy = cy - (R / S / 2) * S;
  spr.fillRect(hx, hy, S * 2 - 1, S * 2 - 1, TFT_WHITE);
  spr.fillRect(hx + S * 3, hy + S * 3, S - 1, S - 1, TFT_WHITE);
}

// Minimal: biała gałka i czarna kropka; powieki w kolorze tła
static void eyeMinimal(float cx, float cy, int R, int P, uint32_t irisRGB) {
  spr.fillSprite(c565(0xF4F4EF));
  float rx = 16 + P * 0.42f, ry = rx * 1.25f;
  spr.fillEllipse(cx, cy, rx, ry, c565(irisRGB));
  spr.fillCircle(cx - rx * 0.35f, cy - ry * 0.4f, max(4, (int)(rx * 0.22f)), TFT_WHITE);
}

// strefy mocy jak w HA (KICKR strefa)
static uint32_t zoneColor(float pct) {
  if (pct < 52) return 0x9E9E9E;
  if (pct < 76) return 0x2F80ED;
  if (pct < 91) return 0x27AE60;
  if (pct < 106) return 0xF2C94C;
  if (pct < 121) return 0xF2994A;
  return 0xEB5757;
}

// Licznik: tarcza z podziałką, źrenica jest wskazówką; podczas jazdy pokazuje moc
static void eyeGauge(float cx, float cy, int R, int P, uint32_t irisRGB, float tm) {
  bool live = powerAt && millis() - powerAt < 10000;
  float pct = live ? powerW * 100.0f / max((int)powerFtp, 50) : 0;
  float val = live ? constrain(pct / 150.0f, 0.0f, 1.0f) : 0.18f + 0.08f * sinf(tm * 0.7f) + 0.03f * sinf(tm * 2.3f);
  uint32_t accent = live ? zoneColor(pct) : irisRGB;
  uint16_t face = c565(mixRGB(irisRGB, 0x0B0F14, 0.88f));
  spr.fillCircle(cx, cy, R, c565(mixRGB(accent, 0x000000, 0.35f)));
  spr.fillCircle(cx, cy, R - 5, face);
  // łuk skali 270° (od lewego dołu do prawego dołu); drawArc liczy kąty od dołu zgodnie z ruchem wskazówek
  const float a0 = 45, sweep = 270;
  spr.drawArc(cx, cy, R - 10, R - 16, a0, a0 + sweep, c565(mixRGB(irisRGB, 0x0B0F14, 0.7f)), face, true);
  float aVal = a0 + sweep * val;
  if (aVal > a0 + 1) spr.drawArc(cx, cy, R - 10, R - 16, a0, aVal, c565(accent), face, true);
  // podziałka
  for (int i = 0; i <= 10; i++) {
    float ang = (a0 + sweep * i / 10.0f + 90) * DEG_TO_RAD;
    float r0 = R - 22, r1 = R - (i % 5 == 0 ? 36 : 29);
    spr.drawWideLine(cx + cosf(ang) * r0, cy + sinf(ang) * r0, cx + cosf(ang) * r1, cy + sinf(ang) * r1,
                     i % 5 == 0 ? 3 : 2, c565(mixRGB(0xFFFFFF, 0x0B0F14, 0.25f)), face);
  }
  // wskazówka
  float na = (aVal + 90) * DEG_TO_RAD;
  float L = R - 30;
  spr.drawWedgeLine(cx, cy, cx + cosf(na) * L, cy + sinf(na) * L, 7, 2, c565(accent), face);
  int hub = max(10, P / 3);
  spr.fillCircle(cx, cy, hub, c565(settings.pupilColor == 0 ? 0x1C2228 : settings.pupilColor));
  spr.fillCircle(cx, cy, hub / 2, c565(accent));
  if (live) {
    char b[8]; snprintf(b, sizeof(b), "%d", (int)powerW);
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(TFT_WHITE);
    spr.drawString(b, cx, cy + R * 0.5f, 4);
  }
}

static void drawRoundEye(bool right, float openness, float irisScale, float pupilScale,
                         uint32_t irisRGB, float slant, float offX, float offY) {
  uint16_t bg = c565(settings.bgColor);
  spr.fillSprite(bg);

  float tm = millis() / 1000.0f;
  float amount = lookOv ? max<float>(settings.lookAmount, 70) : settings.lookAmount;
  float maxOff = 8 + amount * 0.28f;
  float cx = CX + (lookX + eyeAdjX) * maxOff + offX;
  float cy = CY + lookY * maxOff + offY;
  int R = (int)(settings.irisSize * irisScale);
  int P = (int)(settings.pupilSize * pupilScale);
  if (P > R - 6) P = R - 6;

  switch (settings.eyeStyle) {
    case STYLE_CAT:    eyeCat(cx, cy, R, P, irisRGB); break;
    case STYLE_ROBOT:  eyeRobot(cx, cy, R, P, irisRGB, tm); break;
    case STYLE_DRAGON: eyeDragon(cx, cy, R, P, irisRGB, tm); break;
    case STYLE_OWL:    eyeOwl(cx, cy, R, P, irisRGB); break;
    case STYLE_GALAXY: eyeGalaxy(cx, cy, R, P, irisRGB, tm); break;
    case STYLE_PIXEL:  eyePixel(cx, cy, R, P, irisRGB); break;
    case STYLE_MINIMAL: eyeMinimal(cx, cy, R, P, irisRGB); break;
    case STYLE_GAUGE:  eyeGauge(cx, cy, R, P, irisRGB, tm); break;
    default:           eyeKawaii(cx, cy, R, P, irisRGB); break;
  }

  if (openness < 0.999f || slant != 0) {
    float half = (R + 14) * max(openness, 0.0f);
    drawLids(right, cx, cy, half, slant, bg, settings.eyeStyle == STYLE_ROBOT || settings.eyeStyle == STYLE_PIXEL || settings.eyeStyle == STYLE_GAUGE);
  }
}

// Łuk (^ albo ‿) – szczęśliwe i śpiące oczy
static void drawArcEye(bool up, uint32_t colorRGB, float offY) {
  uint16_t bg = c565(settings.bgColor);
  spr.fillSprite(bg);
  uint16_t col = c565(colorRGB);
  float cy = up ? 140 + offY : 100 + offY;
  spr.fillCircle(CX, cy, 80, col);
  spr.fillCircle(CX, up ? cy + 30 : cy - 30, 74, bg);
}

static void drawHeart(float scale, uint32_t colorRGB) {
  spr.fillSprite(c565(settings.bgColor));
  uint16_t col = c565(colorRGB);
  float a = 46 * scale;
  float r = a * 1.12f;
  float cy = 108;
  spr.fillCircle(CX - a, cy, r, col);
  spr.fillCircle(CX + a, cy, r, col);
  spr.fillTriangle(CX - a - r * 0.94f, cy + r * 0.34f,
                   CX + a + r * 0.94f, cy + r * 0.34f,
                   CX, cy + a * 2.55f, col);
  spr.fillCircle(CX - a - r * 0.25f, cy - r * 0.35f, max(4, (int)(r * 0.22f)), TFT_WHITE);
}

static void drawStar(float scale, float angle, uint32_t colorRGB) {
  spr.fillSprite(c565(settings.bgColor));
  uint16_t col = c565(colorRGB);
  float ro = 100 * scale, ri = ro * 0.45f;
  float px[10], py[10];
  for (int i = 0; i < 10; i++) {
    float rr = (i % 2 == 0) ? ro : ri;
    float a = angle - PI / 2 + i * PI / 5;
    px[i] = CX + cosf(a) * rr;
    py[i] = CY + 6 + sinf(a) * rr;
  }
  for (int i = 0; i < 10; i++) {
    int j = (i + 1) % 10;
    spr.fillTriangle(CX, CY + 6, px[i], py[i], px[j], py[j], col);
  }
  spr.fillCircle(CX - ro * 0.18f, CY - ro * 0.1f, max(4, (int)(ro * 0.08f)), TFT_WHITE);
}

static void drawBlush(uint32_t colorRGB) {
  uint16_t col = c565(mixRGB(colorRGB, settings.bgColor, 0.35f));
  spr.fillEllipse(CX, 212, 38, 11, col);
}

// ---------- ikony zdarzeń ----------

static void thick(float ax, float ay, float bx, float by, float w, uint16_t col) {
  spr.drawWideLine(ax, ay, bx, by, w, col);
}

static void sparkle(float x, float y, float r, uint16_t col) {
  spr.fillTriangle(x - r, y, x + r, y, x, y - r * 2.2f, col);
  spr.fillTriangle(x - r, y, x + r, y, x, y + r * 2.2f, col);
  spr.fillTriangle(x, y - r, x, y + r, x - r * 2.2f, y, col);
  spr.fillTriangle(x, y - r, x, y + r, x + r * 2.2f, y, col);
}

// własny obrazek na czarnym tle, bez ramki i animacji
static void drawCustomImage() {
  uint16_t pal[16];
  for (int i = 0; i < 16; i++) pal[i] = c565(mixRGB(0x000000, customImgRGB, i / 15.0f));
  spr.fillSprite(TFT_BLACK);
  const uint8_t* p = customImg;
  for (int y = 0; y < OBR_H; y++) {
    for (int x = 0; x < OBR_W; x += 2, p++) {
      if (*p >> 4) spr.drawPixel(x, y, pal[*p >> 4]);
      if (*p & 15) spr.drawPixel(x + 1, y, pal[*p & 15]);
    }
  }
}

static void drawIcon(int icon, float tm, bool right) {
  if (icon == ICON_CUSTOM) {
    if (customImg) { drawCustomImage(); return; }
    icon = ICON_TRIATHLON;                 // obrazek jeszcze nie wgrany
  }
  uint16_t bg = c565(settings.bgColor);
  spr.fillSprite(bg);
  float by = sinf(tm * 3.0f) * 5;          // delikatne "pływanie"
  float pulse = 0.5f + 0.5f * sinf(tm * 4.0f);
  uint16_t white = TFT_WHITE;
  uint16_t ring = c565(mixRGB(settings.irisColor, settings.bgColor, 0.55f));
  spr.drawCircle(CX, CY, 112, ring);
  spr.drawCircle(CX, CY, 111, ring);

  switch (icon) {
    case ICON_PRINTER: {
      // drukarka 3D: rama, belka z głowicą, stół i model rosnący warstwami
      uint16_t frame = c565(0x5A6270), dark = c565(0x2B3038);
      uint16_t fil = c565(settings.irisColor), green = c565(0x2ECC71);
      int y0 = 48 + by;
      spr.fillRoundRect(46, y0, 148, 150, 12, frame);                    // obudowa
      spr.fillRoundRect(56, y0 + 10, 128, 124, 6, dark);                 // wnętrze
      spr.fillRect(46, y0 + 140, 148, 10, frame);                        // podstawa
      // z danymi z drukarki: prawdziwy postęp; bez danych: cykl 4 s druku i 1,5 s gotowe
      bool realProg = progressPct >= 0;
      float cyc = fmodf(tm, 5.5f);
      bool done = realProg ? progressPct >= 100 : cyc > 4.0f;
      float prog = realProg ? progressPct / 100.0f : (done ? 1.0f : cyc / 4.0f);
      int layers = 1 + (int)(prog * 9);
      int plateY = y0 + 118;
      spr.fillRect(64, plateY, 112, 6, c565(0xAAB2BD));                  // stół
      // model: lekko zwężająca się wieża z warstw
      for (int i = 0; i < layers && i < 10; i++) {
        int w = 46 - i * 2;
        int ly = plateY - 6 - i * 6;
        spr.fillRect(CX - w / 2, ly, w, 5, fil);
      }
      int topY = plateY - 6 - (layers - 1) * 6;
      int barY = topY - 16;
      spr.fillRect(58, barY, 124, 5, c565(0xC9D1DA));                    // belka X
      float hx = done ? 160 : CX + sinf(tm * 7.0f) * 20;                 // głowica jeździ po warstwie
      spr.fillRoundRect(hx - 12, barY - 6, 24, 16, 3, c565(0xE8ECF0));
      spr.fillTriangle(hx - 5, barY + 10, hx + 5, barY + 10, hx, barY + 16, c565(0xF0993B));
      if (done) {
        spr.fillCircle(CX, y0 + 50, 22, green);
        thick(CX - 11, y0 + 50, CX - 3, y0 + 59, 5, white);
        thick(CX - 3, y0 + 59, CX + 12, y0 + 41, 5, white);
      } else {
        spr.fillCircle(180, y0 + 145, 3, c565(mixRGB(0x2ECC71, 0x000000, 1 - pulse)));
      }
      if (realProg) {   // procent pod drukarką
        char b[8]; snprintf(b, sizeof(b), "%d%%", progressPct);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(white);
        spr.drawString(b, CX, 216, 4);
      }
      break;
    }
    case ICON_DISHWASHER: {
      spr.fillCircle(CX, CY + by, 72, white);
      spr.fillCircle(CX, CY + by, 54, c565(0xDDE6EE));
      spr.drawCircle(CX, CY + by, 54, c565(0xB8C4CF));
      uint16_t sp = c565(0x4FC3F7);
      float k = 0.7f + 0.3f * pulse;
      sparkle(60, 60 + by, 7 * k, sp);
      sparkle(185, 75 + by, 5 * (1.7f - k), sp);
      sparkle(178, 182 + by, 6 * k, sp);
      break;
    }
    case ICON_WASHER: {
      spr.fillRoundRect(55, 40 + by, 130, 160, 16, white);
      spr.fillRect(55, 72 + by, 130, 3, c565(0xC9D2DA));
      spr.fillCircle(78, 57 + by, 6, c565(0x9AA5B1));
      spr.fillCircle(98, 57 + by, 6, c565(0x9AA5B1));
      spr.fillCircle(CX, 138 + by, 46, c565(0x34495E));
      spr.fillCircle(CX, 138 + by, 38, c565(0x4FC3F7));
      float w = sinf(tm * 5) * 6;                                        // fala wody
      spr.fillRect(CX - 38, 135 + by + w, 76, 3, c565(0xB3E5FC));
      spr.fillCircle(CX - 14, 124 + by, 6, c565(0xE1F5FE));
      break;
    }
    case ICON_MAIL: {
      spr.fillRoundRect(42, 70 + by, 156, 104, 10, white);
      uint16_t ln = c565(0x9AA5B1);
      thick(46, 76 + by, CX, 132 + by, 5, ln);
      thick(CX, 132 + by, 194, 76 + by, 5, ln);
      spr.fillCircle(190, 70 + by, 16 + 3 * pulse, c565(0xE74C3C));
      break;
    }
    case ICON_BELL: {
      float sway = sinf(tm * 9) * 8;
      uint16_t gold = c565(0xF5B700);
      spr.fillCircle(CX + sway * 0.3f, 92 + by, 46, gold);
      spr.fillTriangle(CX - 46 + sway * 0.3f, 92 + by, CX + 46 + sway * 0.3f, 92 + by,
                       CX + sway * 0.6f, 175 + by, gold);
      spr.fillRoundRect(52 + sway * 0.6f, 150 + by, 136, 22, 10, gold);
      spr.fillCircle(CX + sway * 0.4f, 46 + by, 8, gold);
      spr.fillCircle(CX + sway * 1.3f, 186 + by, 13, c565(0xC48F00));
      break;
    }
    case ICON_WARNING: {
      uint16_t amber = c565(mixRGB(0xF39C12, 0xE74C3C, pulse * 0.6f));
      spr.fillTriangle(CX, 40 + by, 28, 192 + by, 212, 192 + by, amber);
      spr.fillRoundRect(CX - 9, 85 + by, 18, 62, 8, TFT_BLACK);
      spr.fillCircle(CX, 167 + by, 10, TFT_BLACK);
      break;
    }
    case ICON_TREE: {
      uint16_t g1 = c565(0x2E8B3A), g2 = c565(0x3FA34D);
      spr.fillTriangle(CX, 40 + by, 70, 110 + by, 170, 110 + by, g2);
      spr.fillTriangle(CX, 75 + by, 55, 150 + by, 185, 150 + by, g1);
      spr.fillTriangle(CX, 110 + by, 42, 190 + by, 198, 190 + by, g2);
      spr.fillRect(CX - 12, 190 + by, 24, 22, c565(0x7A4A22));
      static const uint32_t bc[4] = {0xE74C3C, 0xF5B700, 0x4FC3F7, 0xEC6CC8};
      static const int bx[7] = {104, 140, 88, 128, 160, 76, 150};
      static const int byy[7] = {95, 102, 132, 140, 128, 175, 172};
      for (int i = 0; i < 7; i++) {
        bool on = ((int)(tm * 2.5f) + i) % 3 != 0;
        uint32_t col = bc[i % 4];
        spr.fillCircle(bx[i], byy[i] + by, 7, c565(on ? col : mixRGB(col, 0x000000, 0.55f)));
      }
      uint16_t gold = c565(0xFFD23F);
      float k = 1.0f + 0.15f * sinf(tm * 4);
      for (int i = 0; i < 5; i++) {
        float a0 = -PI / 2 + i * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5;
        float cy = 36 + by;
        spr.fillTriangle(CX, cy, CX + cosf(a0) * 18 * k, cy + sinf(a0) * 18 * k,
                         CX + cosf(a1) * 7 * k, cy + sinf(a1) * 7 * k, gold);
        spr.fillTriangle(CX, cy, CX + cosf(a0) * 18 * k, cy + sinf(a0) * 18 * k,
                         CX + cosf(a2) * 7 * k, cy + sinf(a2) * 7 * k, gold);
      }
      break;
    }
    case ICON_GIFT: {
      float wob = sinf(tm * 6) * 3;
      uint16_t red = c565(0xD63B3B), gold = c565(0xF5C542);
      spr.fillRoundRect(55 + wob, 110 + by, 130, 90, 8, red);
      spr.fillRoundRect(48 + wob, 92 + by, 144, 26, 6, c565(0xE85050));
      spr.fillRect(CX - 9 + wob, 92 + by, 18, 108, gold);
      spr.fillEllipse(CX - 24 + wob, 78 + by, 26, 15, gold);
      spr.fillEllipse(CX + 24 + wob, 78 + by, 26, 15, gold);
      spr.fillEllipse(CX - 24 + wob, 78 + by, 13, 7, red);
      spr.fillEllipse(CX + 24 + wob, 78 + by, 13, 7, red);
      spr.fillCircle(CX + wob, 84 + by, 11, gold);
      break;
    }
    case ICON_FIREWORKS: {
      static const int fx[3] = {78, 160, 118};
      static const int fy[3] = {90, 80, 160};
      static const uint32_t fc[3] = {0xFFD23F, 0xEC6CC8, 0x4FC3F7};
      for (int b = 0; b < 3; b++) {
        float ph = fmodf(tm / 1.6f + b * 0.33f, 1.0f);
        float r = 12 + ph * 62;
        uint16_t col = c565(mixRGB(fc[b], settings.bgColor, ph * ph));
        for (int i = 0; i < 12; i++) {
          float a = i * PI / 6 + b;
          spr.drawWideLine(fx[b] + cosf(a) * r * 0.55f, fy[b] + sinf(a) * r * 0.55f,
                           fx[b] + cosf(a) * r, fy[b] + sinf(a) * r, 4, col);
        }
        if (ph < 0.2f) spr.fillCircle(fx[b], fy[b], 6, c565(0xFFFFFF));
      }
      break;
    }
    case ICON_MEDAL: {
      spr.fillTriangle(88, 30 + by, 118, 30 + by, 132, 110 + by, c565(0xD63B3B));
      spr.fillTriangle(88, 30 + by, 102, 110 + by, 132, 110 + by, c565(0xD63B3B));
      spr.fillTriangle(122, 30 + by, 152, 30 + by, 108, 110 + by, c565(0x2F6FD6));
      spr.fillTriangle(152, 30 + by, 138, 110 + by, 108, 110 + by, c565(0x2F6FD6));
      spr.fillCircle(CX, 148 + by, 58, c565(0xB8860B));
      spr.fillCircle(CX, 148 + by, 50, c565(0xF5C542));
      uint16_t dk = c565(0xC9961A);
      for (int i = 0; i < 5; i++) {
        float a0 = -PI / 2 + i * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5;
        float cy = 150 + by;
        spr.fillTriangle(CX, cy, CX + cosf(a0) * 30, cy + sinf(a0) * 30, CX + cosf(a1) * 12, cy + sinf(a1) * 12, dk);
        spr.fillTriangle(CX, cy, CX + cosf(a0) * 30, cy + sinf(a0) * 30, CX + cosf(a2) * 12, cy + sinf(a2) * 12, dk);
      }
      float sh = fmodf(tm * 0.8f, 1.0f);
      if (sh < 0.3f) spr.fillCircle(CX - 30 + sh * 200, 125 + by, 6, c565(0xFFFFFF));
      break;
    }
    case ICON_BIKE: {
      // rower szosowy: kręcące się koła i korba, przesuwająca się droga
      uint16_t frame = c565(settings.irisColor);
      uint16_t tyre = c565(0xE6E6E6), spoke = c565(0x8A8A8A), road = c565(0x6B6B6B);
      float yb = 4 * sinf(tm * 12);   // lekkie podskakiwanie
      for (int i = 0; i < 8; i++) {
        float x = i * 40 - fmodf(tm * 140, 40);
        spr.drawFastHLine(x, 198, 20, road);
      }
      spr.drawFastHLine(20, 190, 200, road);
      for (int i = 0; i < 3; i++) {
        float x = 10 + fmodf(tm * 200 + i * 23, 30);
        spr.drawFastHLine(x, 120 + i * 14, 14, spoke);
      }
      const float rx = 72, fx2 = 172, wy = 152 + yb, wr = 36;
      float rot = -tm * 9;
      for (int w = 0; w < 2; w++) {
        float cx = w ? fx2 : rx;
        for (int k = 0; k < 6; k++) {
          float a = rot + k * PI / 3;
          spr.drawLine(cx, wy, cx + cosf(a) * (wr - 3), wy + sinf(a) * (wr - 3), spoke);
        }
        spr.drawCircle(cx, wy, wr, tyre);
        spr.drawCircle(cx, wy, wr - 1, tyre);
        spr.drawCircle(cx, wy, wr - 2, tyre);
        spr.fillCircle(cx, wy, 3, tyre);
      }
      float bbx = 116, bby = 154 + yb;          // suport
      float stx = 104, sty = 100 + yb;          // góra rury podsiodłowej
      float htx = 160, hty = 102 + yb;          // góra główki ramy
      float hbx = 164, hby = 116 + yb;          // dół główki ramy
      spr.drawWideLine(rx, wy, bbx, bby, 5, frame);      // dolne widełki
      spr.drawWideLine(rx, wy, stx, sty, 5, frame);      // górne widełki
      spr.drawWideLine(stx, sty, bbx, bby, 6, frame);    // rura podsiodłowa
      spr.drawWideLine(stx, sty, htx, hty, 6, frame);    // rura górna
      spr.drawWideLine(hbx, hby, bbx, bby, 7, frame);    // rura dolna
      spr.drawWideLine(htx, hty, hbx, hby, 7, frame);    // główka
      spr.drawWideLine(hbx, hby, fx2, wy, 5, frame);     // widelec
      spr.drawWideLine(stx - 2, sty, stx - 5, sty - 12, 4, tyre);   // sztyca
      spr.drawWideLine(stx - 18, sty - 14, stx + 8, sty - 14, 6, c565(0x2B2B2B)); // siodło
      spr.drawWideLine(htx, hty, htx + 10, hty - 6, 4, tyre);       // mostek
      spr.drawWideLine(htx + 10, hty - 6, htx + 22, hty - 5, 4, tyre);  // kierownica
      spr.drawWideLine(htx + 22, hty - 5, htx + 25, hty + 6, 4, tyre);  // baranek
      spr.drawWideLine(htx + 25, hty + 6, htx + 18, hty + 14, 4, tyre);
      float ca = tm * 9;
      float px1 = bbx + cosf(ca) * 15, py1 = bby + sinf(ca) * 15;
      float px2 = bbx - cosf(ca) * 15, py2 = bby - sinf(ca) * 15;
      spr.drawWideLine(px2, py2, px1, py1, 4, c565(0xBDBDBD));      // korba
      spr.fillCircle(bbx, bby, 8, c565(0x9E9E9E));                  // zębatka
      spr.drawWideLine(px1 - 6, py1, px1 + 6, py1, 4, c565(0x2B2B2B)); // pedały
      spr.drawWideLine(px2 - 6, py2, px2 + 6, py2, 4, c565(0x2B2B2B));
      break;
    }
    case ICON_TRIATHLON: {
      // trzy dyscypliny na czarnym tle: obracające się łuki i symbole pływania, roweru i biegu
      spr.fillSprite(TFT_BLACK);
      const uint32_t cols[3] = {0x3D8FD6, 0xF0993B, 0x8BC34A};
      int base = (int)(tm * 35) % 360;
      for (int k = 0; k < 3; k++) {
        int a0 = (base + k * 120 + 12) % 360;
        int a1 = a0 + 96;
        uint16_t col = c565(cols[k]);
        if (a1 <= 360) spr.drawArc(CX, CY, 114, 103, a0, a1, col, TFT_BLACK, true);
        else {
          spr.drawArc(CX, CY, 114, 103, a0, 360, col, TFT_BLACK, true);
          spr.drawArc(CX, CY, 114, 103, 0, a1 - 360, col, TFT_BLACK, true);
        }
      }
      // pływanie: dwie falujące linie
      uint16_t blue = c565(cols[0]);
      for (int row = 0; row < 2; row++) {
        float px = 78, py = 72 + row * 16 + 6 * sinf((78 + tm * 70) / 9.0f + row);
        for (int x = 82; x <= 162; x += 4) {
          float y = 72 + row * 16 + 6 * sinf((x + tm * 70) / 9.0f + row);
          spr.drawWideLine(px, py, x, y, 4, blue);
          px = x; py = y;
        }
      }
      // rower
      uint16_t orange = c565(cols[1]);
      float rwx = 138, fwx = 178, wy = 162, wr = 15, rot = -tm * 8;
      for (int w = 0; w < 2; w++) {
        float cx = w ? fwx : rwx;
        spr.drawCircle(cx, wy, wr, orange);
        spr.drawCircle(cx, wy, wr - 1, orange);
        spr.drawCircle(cx, wy, wr - 2, orange);
        for (int k = 0; k < 3; k++) {
          float a = rot + k * PI / 3;
          spr.drawLine(cx - cosf(a) * (wr - 3), wy - sinf(a) * (wr - 3), cx + cosf(a) * (wr - 3), wy + sinf(a) * (wr - 3), orange);
        }
      }
      spr.drawWideLine(rwx, wy, 157, wy, 3, orange);
      spr.drawWideLine(rwx, wy, 152, 142, 3, orange);
      spr.drawWideLine(152, 142, 157, wy, 3, orange);
      spr.drawWideLine(152, 142, 172, 142, 3, orange);
      spr.drawWideLine(172, 142, fwx, wy, 3, orange);
      spr.drawWideLine(146, 136, 158, 136, 4, orange);   // siodło
      spr.drawWideLine(172, 142, 180, 137, 3, orange);   // kierownica
      // bieg: dwa ślady stóp w rytmie kroku
      uint16_t green = c565(cols[2]);
      bool step = fmodf(tm * 2.2f, 2.0f) < 1.0f;
      float fx1 = 74, fy1 = 172, fx2 = 96, fy2 = 146;
      uint16_t c1 = step ? green : c565(mixRGB(cols[2], 0x000000, 0.55f));
      uint16_t c2 = step ? c565(mixRGB(cols[2], 0x000000, 0.55f)) : green;
      spr.fillEllipse(fx1, fy1, 7, 12, c1);
      spr.fillCircle(fx1 - 4, fy1 - 17, 3, c1); spr.fillCircle(fx1 + 1, fy1 - 19, 3, c1); spr.fillCircle(fx1 + 6, fy1 - 17, 2, c1);
      spr.fillEllipse(fx2, fy2, 7, 12, c2);
      spr.fillCircle(fx2 - 4, fy2 - 17, 3, c2); spr.fillCircle(fx2 + 1, fy2 - 19, 3, c2); spr.fillCircle(fx2 + 6, fy2 - 17, 2, c2);
      break;
    }
    case ICON_GATE: {
      // garaż z bramą: lamele bramy powoli podnoszą się i opadają, migająca lampka ostrzegawcza
      uint16_t wall = c565(0x5A6270), slat = c565(0xC9D1DA), slat2 = c565(0x9AA3AE), dark = c565(0x1A1E24);
      int y0 = 70 + by;
      spr.fillTriangle(40, y0, 200, y0, 120, y0 - 40, wall);            // dach
      spr.fillRect(52, y0, 136, 112, wall);                              // ściany
      spr.fillRect(66, y0 + 14, 108, 98, dark);                          // otwór bramy
      float open = 0.5f + 0.5f * sinf(tm * 1.2f);                        // 0 = zamknięta, 1 = w połowie otwarta
      int h = 98 - (int)(open * 45);
      for (int yy = 0; yy < h; yy += 12) spr.fillRect(68, y0 + 14 + yy, 104, min(10, h - yy), (yy / 12) & 1 ? slat2 : slat);
      uint16_t lamp = (fmodf(tm, 0.8f) < 0.4f) ? c565(0xFFB020) : c565(0x5A4010);
      spr.fillCircle(120, y0 - 14, 7, lamp);
      break;
    }
    case ICON_PAW: {
      // ślad łapy: poduszka i cztery palce, delikatnie "stąpa" (pulsuje kolejno)
      uint32_t base = 0xE0A458;                                           // ciepły złoty, jak sierść goldena
      uint16_t c = c565(base);
      float k = 1.0f + 0.05f * sinf(tm * 4);
      spr.fillEllipse(CX, CY + 38 + by, 52 * k, 34 * k, c);           // poduszka: trzy płaty
      spr.fillEllipse(CX, CY + 20 + by, 32 * k, 30 * k, c);
      spr.fillEllipse(CX - 30, CY + 44 + by, 24 * k, 22 * k, c);
      spr.fillEllipse(CX + 30, CY + 44 + by, 24 * k, 22 * k, c);
      const float tx[4] = {-62, -24, 24, 62}, ty[4] = {-14, -46, -46, -14};
      for (int i = 0; i < 4; i++) {
        float st = 1.0f + 0.12f * max(0.0f, sinf(tm * 5 - i * 0.9f));
        spr.fillEllipse(CX + tx[i], CY + ty[i] + by, 18 * st, 23 * st, c);
      }
      break;
    }
    case ICON_OK:
    default: {
      float k = 0.92f + 0.08f * pulse;
      spr.fillCircle(CX, CY + by, 82 * k, c565(0x2ECC71));
      thick(78, 122 + by, 108, 152 + by, 16, white);
      thick(108, 152 + by, 165, 92 + by, 16, white);
      break;
    }
  }
}

// pierścień postępu (od góry, zgodnie z ruchem wskazówek)
static void drawProgressRing(int pct) {
  uint16_t bgc = c565(mixRGB(settings.irisColor, settings.bgColor, 0.8f));
  uint16_t fg = c565(mixRGB(settings.irisColor, 0xFFFFFF, 0.25f));
  spr.drawArc(CX, CY, 119, 110, 0, 360, bgc, c565(settings.bgColor), false);
  if (pct <= 0) return;
  int span = pct * 360 / 100;
  // w TFT_eSPI kąt 0 jest na dole; góra to 180
  int start = 180, end = 180 + span;
  if (end <= 360) spr.drawArc(CX, CY, 119, 110, start, end, fg, c565(settings.bgColor), true);
  else {
    spr.drawArc(CX, CY, 119, 110, start, 360, fg, c565(settings.bgColor), true);
    spr.drawArc(CX, CY, 119, 110, 0, end - 360, fg, c565(settings.bgColor), true);
  }
}

static void drawSnow(int eye, float dt) {
  if (!flakesInit) {
    for (int e = 0; e < 2; e++)
      for (auto &f : flakes[e]) { f.x = random(0, W); f.y = random(0, H); f.v = frand(18, 45); f.r = random(1, 4); }
    flakesInit = true;
  }
  for (auto &f : flakes[eye]) {
    f.y += f.v * dt;
    f.x += sinf((f.y + f.v) * 0.05f) * 0.4f;
    if (f.y > H + 4) { f.y = -4; f.x = random(0, W); }
    spr.fillCircle(f.x, f.y, f.r, TFT_WHITE);
  }
}

// ---------- logika ----------

static void updateLook(uint32_t now, Mood m) {
  float amt = settings.lookAmount / 100.0f;
  if (pendingLook) {
    pendingLook = false;
    lookOv = true;
    lookOvX = pendingLookX;
    lookOvY = pendingLookY;
    lookOvUntil = now + pendingLookMs;
  }
  if (lookOv) {
    if ((int32_t)(now - lookOvUntil) >= 0) {
      lookOv = false;
      tgtX = 0; tgtY = 0;
      nextSaccade = now + 500;
    } else {
      tgtX = lookOvX;
      tgtY = lookOvY;
    }
  }
  if (!lookOv && now >= nextSaccade) {
    if (random(0, 100) < 30) { tgtX = 0; tgtY = 0; }  // często wraca na środek
    else { tgtX = frand(-1, 1) * amt; tgtY = frand(-0.6f, 0.6f) * amt; }
    uint32_t wait = random(700, 3500);
    if (m == MOOD_SLEEPY) { tgtY = 0.5f; tgtX *= 0.3f; wait *= 2; }
    if (m == MOOD_SAD) { tgtY = 0.55f; tgtX *= 0.4f; }
    if (m == MOOD_ANGRY) { tgtY = 0; tgtX *= 0.3f; }
    nextSaccade = now + wait;
  }
  float k = (m == MOOD_SLEEPY) ? 0.08f : 0.28f;
  lookX += (tgtX - lookX) * k;
  lookY += (tgtY - lookY) * k;
}

static float blinkOpenness(uint32_t now, Mood m) {
  if (pendingBlink) { pendingBlink = false; blinking = true; blinkStart = now; }
  bool canBlink = (m == MOOD_NORMAL || m == MOOD_SLEEPY || m == MOOD_SURPRISED ||
                   m == MOOD_ANGRY || m == MOOD_SAD);
  if (!blinking && canBlink && now >= nextBlink) {
    blinking = true;
    blinkStart = now;
    doubleBlink = random(0, 100) < 15;
  }
  blinkDur = (m == MOOD_SLEEPY) ? 450 : 170;
  if (settings.eyeStyle == STYLE_OWL) blinkDur = blinkDur * 2 + 80;   // sowa mruga powoli i ciężko
  if (!blinking) return 1.0f;
  uint32_t t = now - blinkStart;
  uint32_t total = doubleBlink ? blinkDur * 2 + 80 : blinkDur;
  if (t >= total) {
    blinking = false;
    doubleBlink = false;
    float avg = max<uint8_t>(settings.blinkEvery, 1) * 1000.0f;
    if (m == MOOD_SLEEPY) avg *= 0.6f;
    nextBlink = now + (uint32_t)(avg * frand(0.5f, 1.5f));
    return 1.0f;
  }
  if (doubleBlink && t > blinkDur) {
    if (t < blinkDur + 80) return 1.0f;
    t -= blinkDur + 80;
  }
  return fabsf(cosf(PI * (float)t / blinkDur));
}

// ---------- charakter: wybryki ----------

static void scheduleQuirk(uint32_t now) {
  if (settings.quirks == 0) { nextQuirk = now + 60000; return; }
  float base = 25000.0f - (settings.quirks / 100.0f) * 21000.0f;  // 25 s .. 4 s
  nextQuirk = now + (uint32_t)(base * frand(0.6f, 1.4f));
}

static void startQuirk(Quirk q, uint32_t now) {
  quirk = q;
  quirkStart = now;
  switch (q) {
    case Q_WINK:   quirkDur = 450; winkEye = random(0, 2); break;
    case Q_GLANCE: {
      quirkDur = 900;
      lookOv = true;
      lookOvX = random(0, 2) ? 1.0f : -1.0f;
      lookOvY = frand(-0.25f, 0.25f);
      lookOvUntil = now + 650;
      break;
    }
    case Q_CROSS:  quirkDur = 1500; break;
    case Q_SQUINT: quirkDur = 1100; break;
    case Q_YAWN:   quirkDur = 2400; break;
    default:       quirkDur = 0; break;
  }
}

static void updateQuirks(uint32_t now, Mood m) {
  if (pendingWink) { pendingWink = false; startQuirk(Q_WINK, now); return; }
  if (quirk != Q_NONE && now - quirkStart >= quirkDur) { quirk = Q_NONE; scheduleQuirk(now); }
  if (quirk != Q_NONE) return;
  if (nextQuirk == 0) { scheduleQuirk(now); return; }
  if ((int32_t)(now - nextQuirk) < 0 || blinking || lookOv) return;
  if (m == MOOD_NORMAL) {
    int r = random(0, 100);
    if (r < 30)      startQuirk(Q_WINK, now);
    else if (r < 65) startQuirk(Q_GLANCE, now);
    else if (r < 80) startQuirk(Q_CROSS, now);
    else             startQuirk(Q_SQUINT, now);
  } else if (m == MOOD_SLEEPY) {
    startQuirk(Q_YAWN, now);
  } else {
    scheduleQuirk(now);
  }
}

// mnożnik otwarcia dla jednego oka (0 = lewe, 1 = prawe)
static float quirkOpen(int eye, uint32_t now) {
  if (quirk == Q_NONE) return 1.0f;
  float t = (now - quirkStart) / (float)max<uint32_t>(quirkDur, 1);
  if (t > 1) t = 1;
  switch (quirk) {
    case Q_WINK:   return eye == winkEye ? fabsf(cosf(PI * t)) : 0.88f;
    case Q_SQUINT: return 1.0f - 0.45f * sinf(PI * t);
    case Q_YAWN:
      if (t < 0.35f) return 1.0f - t / 0.35f;
      if (t < 0.65f) return 0.0f;
      return (t - 0.65f) / 0.35f;
    default:       return 1.0f;
  }
}

// zez: lewe oko patrzy w prawo, prawe w lewo
static float quirkCross(int eye, uint32_t now) {
  if (quirk != Q_CROSS) return 0;
  float t = (now - quirkStart) / (float)quirkDur;
  float e = min(1.0f, sinf(PI * min(t, 1.0f)) * 1.6f);
  return (eye == 0 ? 0.6f : -0.6f) * e;
}


// ---------- druk: oko zapełnia się warstwami filamentu ----------
static void drawPrintEye(bool right, float open, float tm) {
  uint16_t bg = c565(settings.bgColor);
  spr.fillSprite(bg);
  float amount = settings.lookAmount;
  float maxOff = 8 + amount * 0.28f;
  float cx = CX + lookX * maxOff, cy = CY + lookY * maxOff;
  int R = settings.irisSize;
  spr.fillCircle(cx, cy, R, c565(0x2A2E36));
  int Ri = R - 5;
  float p = constrain(progressPct, 0, 100) / 100.0f;
  float lvl = cy + Ri - 2 * Ri * p;
  uint16_t c1 = c565(filamentRGB), c2 = c565(mixRGB(filamentRGB, 0x000000, 0.2f));
  for (int y = max((int)lvl, (int)(cy - Ri)); y <= cy + Ri; y++) {
    float dy = y - cy;
    float hw = sqrtf(max(0.0f, Ri * Ri - dy * dy));
    int band = (int)((cy + Ri - y) / 6) & 1;
    spr.drawFastHLine(cx - hw, y, 2 * hw, band ? c2 : c1);
  }
  // dysza jeździ po ostatniej warstwie
  float dyl = lvl - cy;
  float hwl = sqrtf(max(0.0f, Ri * Ri - dyl * dyl));
  float nx = cx + sinf(tm * 1.7f) * hwl * 0.7f;
  spr.fillTriangle(nx - 7, lvl - 14, nx + 7, lvl - 14, nx, lvl - 3, c565(0xE8ECF0));
  spr.fillCircle(nx, lvl - 1, 3, c565(mixRGB(0xFFD28A, filamentRGB, 0.3f + 0.3f * sinf(tm * 9))));
  // źrenica z procentem
  int pr = max(22, R * 3 / 10);
  spr.fillCircle(cx, cy, pr, c565(settings.pupilColor));
  spr.fillCircle(cx - R * 0.4f, cy - R * 0.44f, max(6, R / 9), TFT_WHITE);
  char b[8]; snprintf(b, sizeof(b), "%d%%", progressPct);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TFT_WHITE);
  spr.drawString(b, cx, cy + 1, pr >= 28 ? 4 : 2);
  if (open < 0.999f) drawLids(right, cx, cy, (R + 14) * max(open, 0.0f), 0, bg);
}

// ---------- druk: ekran z procentem i czasem do końca ----------
static void segDigit(int d, int x, int y, int w, int h, int t, uint16_t on, uint16_t off, bool drawOff);

// znak % rysowany ręcznie, w dowolnym rozmiarze
static void bigPercent(int x, int y, int w, int h, int t, uint16_t col) {
  int r = t * 3 / 4;
  spr.fillCircle(x + r, y + r, r, col);
  spr.fillCircle(x + w - r, y + h - r, r, col);
  spr.drawWideLine(x + w - t * 0.4f, y + t * 0.3f, x + t * 0.4f, y + h - t * 0.3f, t * 0.7f, col, c565(0x0B0F14));
}

static void drawPrintInfo() {
  uint16_t face = c565(0x0B0F14);
  spr.fillSprite(face);
  float p = constrain(progressPct, 0, 100) / 100.0f;
  uint16_t fil = c565(filamentRGB), track = c565(0x262B33);
  spr.drawArc(CX, CY, 116, 106, 0, 360, track, face, true);
  int a1 = 180 + (int)(360 * p);                       // drawArc: 0° na dole, 180° na górze
  if (p > 0.005f) {
    if (a1 <= 360) spr.drawArc(CX, CY, 116, 106, 180, a1, fil, face, true);
    else { spr.drawArc(CX, CY, 116, 106, 180, 360, fil, face, true); spr.drawArc(CX, CY, 116, 106, 0, a1 - 360, fil, face, true); }
  }
  // mała drukarka u góry
  uint16_t mut = c565(0x9DA6C7);
  spr.drawRect(107, 30, 26, 21, mut);
  spr.drawRect(108, 31, 24, 19, mut);
  spr.drawFastHLine(110, 37, 20, mut);
  spr.fillTriangle(118, 39, 122, 39, 120, 43, fil);
  spr.fillRect(115, 45, 10, 3, fil);
  // duży procent: własne cyfry 7-segmentowe + znak %
  int pct = constrain(progressPct, 0, 100);
  char b[4]; snprintf(b, sizeof(b), "%d", pct);
  int n = strlen(b);
  int w = n < 3 ? 48 : 36, h = 96, t = n < 3 ? 12 : 10, gap = n < 3 ? 9 : 7, pw = 30;
  int total = n * w + (n - 1) * gap + 10 + pw;
  int x0 = CX - total / 2, y0 = 116 - h / 2;
  for (int i = 0; i < n; i++) segDigit(b[i] - '0', x0 + i * (w + gap), y0, w, h, t, TFT_WHITE, c565(0x161A21), true);
  bigPercent(x0 + n * w + (n - 1) * gap + 10, y0 + h - 42, pw, 42, 9, fil);
  // czas do końca
  int left = printMinLeft;
  if (left >= 0 && printInfoAt) left = max(0, left - (int)((millis() - printInfoAt) / 60000));
  spr.setTextDatum(MC_DATUM);
  if (left >= 0) {
    char tx[32];
    if (left >= 60) snprintf(tx, sizeof(tx), "jeszcze %d h %d min", left / 60, left % 60);
    else snprintf(tx, sizeof(tx), "jeszcze %d min", left);
    spr.setTextColor(TFT_WHITE, face);
    spr.drawString(tx, CX, 186, 2);
    spr.drawString(tx, CX + 1, 186, 2);   // pogrubienie
    struct tm tmv;
    if (getLocalTime(&tmv, 0)) {
      time_t end = time(nullptr) + left * 60;
      localtime_r(&end, &tmv);
      snprintf(tx, sizeof(tx), "koniec ok. %02d:%02d", tmv.tm_hour, tmv.tm_min);
      spr.setTextColor(c565(0x6C759A), face);
      spr.drawString(tx, CX, 206, 2);
    }
  }
}


// ---------- odliczanie do startu ----------
static void drawCountdown(float tm) {
  uint16_t face = c565(0x0B0F14);
  spr.fillSprite(face);
  const uint32_t cols[3] = {0x3D8FD6, 0xF0993B, 0x8BC34A};
  int base = (int)(tm * 30) % 360;
  for (int k = 0; k < 3; k++) {
    int a0 = (base + k * 120 + 10) % 360, a1 = a0 + 100;
    uint16_t col = c565(cols[k]);
    if (a1 <= 360) spr.drawArc(CX, CY, 116, 108, a0, a1, col, face, true);
    else { spr.drawArc(CX, CY, 116, 108, a0, 360, col, face, true); spr.drawArc(CX, CY, 116, 108, 0, a1 - 360, col, face, true); }
  }
  char b[8]; snprintf(b, sizeof(b), "%d", cdDays);
  spr.setTextDatum(MC_DATUM);
  if (cdDays == 0) {
    spr.setTextColor(c565(0xFFD23F), face);
    spr.drawString("DZIS", CX, CY - 8, 4);
    spr.setTextColor(TFT_WHITE, face);
    spr.drawString("START!", CX, CY + 26, 4);
  } else {
    spr.setTextColor(TFT_WHITE, face);
    spr.drawString(b, CX, CY - 10, 7);
    spr.setTextColor(c565(0x9DA6C7), face);
    spr.drawString(cdDays == 1 ? "dzien do startu" : "dni do startu", CX, CY + 38, 2);
  }
  // trzy kropki dyscyplin
  for (int k = 0; k < 3; k++) spr.fillCircle(CX - 24 + k * 24, CY + 66, 5, c565(cols[k]));
}


// ---------- zegar na oczach: lewe oko godziny, prawe minuty (albo odwrotnie) ----------
// Własne cyfry 7-segmentowe: można je narysować w dowolnym rozmiarze, więc wypełniają prawie całe oko.
static const uint8_t SEG_MAP[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};  // bity: a b c d e f g

static void segDigit(int d, int x, int y, int w, int h, int t, uint16_t on, uint16_t off, bool drawOff) {
  uint8_t m = SEG_MAP[d % 10];
  int g = max(2, t / 6);                       // szczelina między segmentami
  int hh = (h - t) / 2;                        // wysokość połowy cyfry
  int r = t / 2;
  struct { int x, y, w, h; } seg[7] = {
    {x + r + g, y,                w - t - 2 * g, t},            // a
    {x + w - t, y + r + g,        t, hh - 2 * g},               // b
    {x + w - t, y + hh + r + g,   t, hh - 2 * g},               // c
    {x + r + g, y + h - t,        w - t - 2 * g, t},            // d
    {x,         y + hh + r + g,   t, hh - 2 * g},               // e
    {x,         y + r + g,        t, hh - 2 * g},               // f
    {x + r + g, y + hh,           w - t - 2 * g, t},            // g
  };
  for (int i = 0; i < 7; i++) {
    bool lit = m & (1 << i);
    if (!lit && !drawOff) continue;
    spr.fillRoundRect(seg[i].x, seg[i].y, seg[i].w, seg[i].h, r, lit ? on : off);
  }
}

// dwie cyfry wyśrodkowane w oku
static void segNumber(int val, int w, int h, int t, int gap, uint16_t on, uint16_t off, bool drawOff, int glowPad = 0, uint16_t glow = 0) {
  int total = 2 * w + gap;
  int x0 = CX - total / 2, y0 = CY - h / 2;
  int d1 = (val / 10) % 10, d2 = val % 10;
  if (glowPad) {                              // poświata: te same segmenty, grubsze i ciemniejsze
    segDigit(d1, x0 - glowPad, y0 - glowPad, w + 2 * glowPad, h + 2 * glowPad, t + 2 * glowPad, glow, 0, false);
    segDigit(d2, x0 + w + gap - glowPad, y0 - glowPad, w + 2 * glowPad, h + 2 * glowPad, t + 2 * glowPad, glow, 0, false);
  }
  segDigit(d1, x0, y0, w, h, t, on, off, drawOff);
  segDigit(d2, x0 + w + gap, y0, w, h, t, on, off, drawOff);
}

static void clockDots(bool hoursSide, uint16_t col) {
  int x = hoursSide ? 229 : 11;               // dwukropek na wewnętrznych brzegach oczu
  spr.fillCircle(x, CY - 20, 5, col);
  spr.fillCircle(x, CY + 20, 5, col);
}

static void drawClock(bool right, float tm) {
  struct tm t;
  if (!getLocalTime(&t, 0)) { spr.fillSprite(TFT_BLACK); return; }
  int h = t.tm_hour, mi = t.tm_min, se = t.tm_sec;
  bool hoursSide = (right == settings.clockSwap);
  int val = hoursSide ? h : mi;
  uint32_t acc = settings.irisColor;
  uint16_t face = c565(0x0B0F14), accent = c565(acc), mut = c565(0x6C759A);
  bool tick = (millis() % 1000) < 600;

  switch (settings.clockStyle) {
    default:
    case 0: {   // cyfrowy: wielkie cyfry na całe oko, cienki pierścień sekund
      spr.fillSprite(face);
      spr.drawArc(CX, CY, 119, 115, 0, 360, c565(0x1E232B), face, true);
      int a = 180 + se * 6;
      if (se > 0) {
        if (a <= 360) spr.drawArc(CX, CY, 119, 115, 180, a, accent, face, true);
        else { spr.drawArc(CX, CY, 119, 115, 180, 360, accent, face, true); spr.drawArc(CX, CY, 119, 115, 0, a - 360, accent, face, true); }
      }
      segNumber(val, 76, 140, 17, 16, TFT_WHITE, c565(0x161A21), true);
      if (tick) clockDots(hoursSide, accent);
      break;
    }
    case 1: {   // analogowy: duża tarcza na całe oko, ta sama na obu oczach
      spr.fillSprite(face);
      for (int i = 0; i < 60; i++) {
        float an = i * 6 * DEG_TO_RAD;
        bool big = i % 5 == 0, q = i % 15 == 0;
        float r0 = 117, r1 = big ? (q ? 92 : 100) : 109;
        spr.drawWideLine(CX + sinf(an) * r0, CY - cosf(an) * r0, CX + sinf(an) * r1, CY - cosf(an) * r1,
                         big ? (q ? 7 : 5) : 2, big ? TFT_WHITE : mut, face);
      }
      float hA = ((h % 12) + mi / 60.0f) * 30 * DEG_TO_RAD;
      float mA = (mi + se / 60.0f) * 6 * DEG_TO_RAD;
      float sA = se * 6 * DEG_TO_RAD;
      spr.drawWedgeLine(CX, CY, CX + sinf(hA) * 66, CY - cosf(hA) * 66, 14, 7, TFT_WHITE, face);
      spr.drawWedgeLine(CX, CY, CX + sinf(mA) * 100, CY - cosf(mA) * 100, 10, 4, TFT_WHITE, face);
      spr.drawWideLine(CX - sinf(sA) * 22, CY + cosf(sA) * 22, CX + sinf(sA) * 108, CY - cosf(sA) * 108, 3, accent, face);
      spr.fillCircle(CX, CY, 11, accent);
      spr.fillCircle(CX, CY, 4, face);
      break;
    }
    case 2: {   // pierścienie: łuk godzin / minut na brzegu, duże cyfry w środku
      spr.fillSprite(face);
      float frac = hoursSide ? ((h % 12) + mi / 60.0f) / 12.0f : (mi + se / 60.0f) / 60.0f;
      uint32_t col = hoursSide ? acc : mixRGB(acc, 0xFF4FA3, 0.45f);
      spr.drawArc(CX, CY, 118, 104, 0, 360, c565(mixRGB(col, 0x0B0F14, 0.82f)), face, true);
      int a = 180 + (int)(360 * frac);
      if (frac > 0.003f) {
        if (a <= 360) spr.drawArc(CX, CY, 118, 104, 180, a, c565(col), face, true);
        else { spr.drawArc(CX, CY, 118, 104, 180, 360, c565(col), face, true); spr.drawArc(CX, CY, 118, 104, 0, a - 360, c565(col), face, true); }
      }
      if (!hoursSide) {
        float sA = (se + (millis() % 1000) / 1000.0f) * 6 * DEG_TO_RAD;
        spr.fillCircle(CX + sinf(sA) * 111, CY - cosf(sA) * 111, 4, TFT_WHITE);
      }
      segNumber(val, 64, 122, 15, 12, TFT_WHITE, c565(0x161A21), true);
      break;
    }
    case 3: {   // nixie: pomarańczowe świecące cyfry z poświatą i wygaszonymi segmentami
      spr.fillSprite(TFT_BLACK);
      spr.drawCircle(CX, CY, 118, c565(0x2A1608));
      for (int x = 24; x < 220; x += 12) spr.drawFastVLine(x, 30, 180, c565(0x0C0703));   // siateczka lampy
      uint16_t core = c565(0xFF8A2A);
      segNumber(val, 74, 140, 12, 18, core, c565(0x1E0E04), true, 4, c565(0x5A2404));
      segNumber(val, 66, 132, 4, 26, c565(0xFFD3A0), 0, false);          // jasny "drucik" pośrodku segmentów
      clockDots(hoursSide, tick ? core : c565(0x3A1A06));
      break;
    }
  }
}

static void renderEye(bool right, Mood m, uint32_t now, float openBlink) {
  float tm = (now - moodStart) / 1000.0f;
  switch (m) {
    case MOOD_NORMAL:
      drawRoundEye(right, openBlink, 1.0f, 1.0f, settings.irisColor, 0, 0, 0);
      break;
    case MOOD_SLEEPY: {
      float droop = 0.42f + 0.06f * sinf(tm * 0.8f);
      drawRoundEye(right, min(openBlink, droop), 1.0f, 0.95f, settings.irisColor, 0, 0, 6);
      break;
    }
    case MOOD_SURPRISED: {
      float pop = tm < 0.35f ? 1.0f + 0.15f * sinf(tm / 0.35f * PI) : 1.0f;
      float shake = tm < 1.2f ? sinf(tm * 60) * 3 : 0;
      drawRoundEye(right, openBlink, 1.08f * pop, 0.42f, settings.irisColor, 0, shake, 0);
      break;
    }
    case MOOD_ANGRY: {
      uint32_t col = 0xE3241B;   // zła mina: zawsze czerwone oczy, niezależnie od koloru tęczówki
      float shake = sinf(tm * 40) * 1.5f;
      drawRoundEye(right, min(openBlink, 0.8f), 0.95f, 0.85f, col, 0.55f, shake, 4);
      break;
    }
    case MOOD_SAD:
      drawRoundEye(right, min(openBlink, 0.85f), 1.0f, 1.1f, settings.irisColor, -0.38f, 0, 8);
      break;
    case MOOD_HAPPY: {
      float bob = sinf(tm * 5.0f) * 5;
      drawArcEye(true, settings.irisColor, bob);
      if (settings.blush) drawBlush(settings.heartColor);
      break;
    }
    case MOOD_SLEEP: {
      float breath = sinf(tm * 1.4f) * 3;
      drawArcEye(false, settings.irisColor, breath + 20);
      if (right) {
        // małe "z" unoszące się do góry
        float p = fmodf(tm * 0.35f, 1.0f);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(c565(mixRGB(0xFFFFFF, settings.bgColor, p)));
        spr.drawString("z", 170 + p * 30, 90 - p * 60, 4);
      }
      break;
    }
    case MOOD_HEARTS: {
      float beat = sinf(tm * 7.5f);
      float s = 0.88f + 0.12f * (beat > 0 ? beat : 0);
      drawHeart(s, settings.heartColor);
      break;
    }
    case MOOD_STARS: {
      float s = 0.9f + 0.08f * sinf(tm * 4);
      drawStar(s, tm * 1.6f * (right ? -1 : 1), settings.starColor);
      break;
    }
    default:
      drawRoundEye(right, openBlink, 1, 1, settings.irisColor, 0, 0, 0);
  }
}

void eyesLoop() {
  uint32_t now = millis();

  if (pendingRotation) { pendingRotation = false; applyRotation(); }
  if (pendingBase >= 0) { baseMood = (Mood)pendingBase; pendingBase = -1; }
  if (pendingTemp >= 0) {
    tempMood = (Mood)pendingTemp;
    pendingTemp = -1;
    tempActive = pendingTempMs > 0;
    tempUntil = now + pendingTempMs;
    if (!tempActive) baseMood = tempMood;
  }
  if (tempActive && (int32_t)(now - tempUntil) >= 0) tempActive = false;

  Mood m = tempActive ? tempMood : baseMood;

  // tryb nocny: kilka sekund zasypiania, potem czarne ekrany; dotyk lub komenda budzi na chwilę
  if (wakeReq) {
    wakeReq = false;
    uint32_t u = now + wakeReqMs;
    if ((int32_t)(u - wakeUntil) > 0) wakeUntil = u;
  }
  bool awake = (int32_t)(wakeUntil - now) > 0;
  if (nightNow && !awake) {
    if (!sleepSince) sleepSince = now;
    if (now - sleepSince > 8000) {
      if (!blackDrawn) {
        selectEye(2);
        tft.fillScreen(TFT_BLACK);
        tft.writecommand(0x28);   // DISPOFF – matryca nie wyświetla obrazu
        tft.writecommand(0x10);   // SLPIN – uśpienie sterownika (podświetlenie bez pinu BLK świeci dalej)
        deselect();
        blackDrawn = true;
        asleepPub = true;
      }
      curIcon = -1;
      delay(40);
      return;
    }
    m = MOOD_SLEEP;
  } else {
    if (blackDrawn) {
      selectEye(2);
      tft.writecommand(0x11);   // SLPOUT
      deselect();
      delay(120);               // sterownik potrzebuje 120 ms po wybudzeniu
      selectEye(2);
      tft.writecommand(0x29);   // DISPON
      deselect();
      firstFrame = true;        // po przebudzeniu oczy powoli się otwierają
    }
    sleepSince = 0;
    blackDrawn = false;
    asleepPub = false;
  }
  if (m != lastShown) {
    lastShown = m;
    moodStart = now;
    blinking = false;
    nextSaccade = now;
    quirk = Q_NONE;
    scheduleQuirk(now);
  }
  curMoodPub = m;
  baseMoodPub = baseMood;

  updateLook(now, m);
  float open = blinkOpenness(now, m);
  updateQuirks(now, m);

  // ikony zdarzeń
  takeCustomImage();
  if (pendingIcon >= 0) {
    curIcon = pendingIcon;
    pendingIcon = -1;
    iconStart = now;
    iconUntil = now + pendingIconMs;
  }
  if (curIcon >= 0 && (int32_t)(now - iconUntil) >= 0) curIcon = -1;

  if (pendingProgress != -2) {
    progressPct = pendingProgress;
    pendingProgress = -2;
    progressUntil = now + 15UL * 60UL * 1000UL;   // bez nowych danych przez 15 min pierścień znika
  }
  if (progressPct >= 0 && (int32_t)(now - progressUntil) >= 0) progressPct = -1;
  // podczas druku: co 5 min (i przy 25/50/75%) na 20 s oko "drukuje się" (12 s), potem ekran z czasem do końca
  if (progressPct >= 0 && progressPct < 100) {
    int ms = progressPct >= 75 ? 75 : progressPct >= 50 ? 50 : progressPct >= 25 ? 25 : 0;
    if (nextPrintShow == 0) { nextPrintShow = now + 20000; lastMilestone = ms; }
    bool milestone = ms > lastMilestone;
    if (!printSeqStart && curIcon < 0 && !tempActive &&
        (milestone || (int32_t)(now - nextPrintShow) >= 0)) {
      printSeqStart = now;
      lastMilestone = ms;
      nextPrintShow = now + 5UL * 60UL * 1000UL;
    }
  } else {
    nextPrintShow = 0;
    printSeqStart = 0;
  }
  if (printSeqStart && (curIcon >= 0 || now - printSeqStart > 20000)) printSeqStart = 0;

  if (settings.xmas && curIcon < 0 && m == MOOD_NORMAL) {
    if (nextXmasIcon == 0) nextXmasIcon = now + 60000;
    else if ((int32_t)(now - nextXmasIcon) >= 0) {
      curIcon = random(0, 2) ? ICON_TREE : ICON_GIFT;
      iconStart = now;
      iconUntil = now + 6000;
      nextXmasIcon = now + random(120, 240) * 1000UL;
    }
  }
  float dtSnow = lastFlakeMs ? (now - lastFlakeMs) / 1000.0f : 0;
  if (dtSnow > 0.2f) dtSnow = 0.2f;
  lastFlakeMs = now;

  // co ma być widać: mina albo ikona (100+)
  if (pendingCountdown >= 0) { cdDays = pendingCountdown; pendingCountdown = -1; cdStart = now; cdUntil = now + pendingCountdownMs; }
  bool cdActive = cdUntil && (int32_t)(now - cdUntil) < 0;
  if (!cdActive) cdUntil = 0;
  // zegar: na żądanie albo co clockEvery minut, o pełnych wielokrotnościach
  if (pendingClockMs) { clkStart = now; clkUntil = now + pendingClockMs; pendingClockMs = 0; }
  if (settings.clockOn && settings.clockEvery > 0) {
    struct tm ct;
    if (getLocalTime(&ct, 0)) {
      int slot = ct.tm_hour * 60 + ct.tm_min;
      if (ct.tm_min % settings.clockEvery == 0 && ct.tm_sec < 5 && slot != clkLastSlot) {
        clkLastSlot = slot;
        if (curIcon < 0 && !printSeqStart && !cdActive) { clkStart = now; clkUntil = now + settings.clockSecs * 1000UL; }
      }
    }
  }
  bool clkActive = clkUntil && (int32_t)(now - clkUntil) < 0;
  if (!clkActive) clkUntil = 0;
  int visual = curIcon >= 0 ? 100 + curIcon : (int)m;
  if (cdActive && curIcon < 0) visual = 302;
  else if (clkActive && curIcon < 0 && !printSeqStart) visual = 303;
  if (curIcon < 0 && printSeqStart) visual = (now - printSeqStart < 12000) ? 300 : 301;   // 300 = oko-druk, 301 = ekran z czasem
  if (firstFrame) {
    firstFrame = false;
    lastVisual = visual;
    lastStyle = settings.eyeStyle;
    transStart = now; transDur = 1100; transOpenOnly = true;      // powolne otwarcie oczu
  } else if (visual != lastVisual || settings.eyeStyle != lastStyle) {
    prevVisual = (visual != lastVisual) ? lastVisual : visual;
    lastVisual = visual;
    lastStyle = settings.eyeStyle;
    transStart = now; transDur = 320; transOpenOnly = false;      // szybkie mrugnięcie
  }
  float tt = transDur ? (now - transStart) / (float)transDur : 1.0f;
  int drawVisual = visual;
  float curtain = 0;                                               // 0 = otwarte, 1 = zamknięte
  if (tt < 1.0f) {
    if (transOpenOnly) {
      float e = tt * tt * (3 - 2 * tt);
      curtain = 1.0f - e;
    } else if (tt < 0.45f) {
      drawVisual = prevVisual;
      curtain = tt / 0.45f;
    } else {
      curtain = 1.0f - (tt - 0.45f) / 0.55f;
    }
  }

  // Gdy oba oczy wyglądają tak samo, rysujemy raz i wysyłamy do obu ekranów naraz (2x mniej danych po SPI).
  bool sym = (drawVisual >= 100) ||
             (drawVisual != MOOD_ANGRY && drawVisual != MOOD_SAD && drawVisual != MOOD_STARS && drawVisual != MOOD_SLEEP);
  if (quirk == Q_WINK || quirk == Q_CROSS) sym = false;
  if (drawVisual == 303 && settings.clockStyle != 1) sym = false;   // zegar: godziny i minuty na różnych oczach
  for (int eye = 0; eye < (sym ? 1 : 2); eye++) {
    eyeAdjX = quirkCross(eye, now);
    if (drawVisual == 300) drawPrintEye(eye == 1, open, (now - printSeqStart) / 1000.0f);
    else if (drawVisual == 301) drawPrintInfo();
    else if (drawVisual == 302) drawCountdown((now - cdStart) / 1000.0f);
    else if (drawVisual == 303) drawClock(eye == 1, (now - clkStart) / 1000.0f);
    else if (drawVisual >= 100) drawIcon(drawVisual - 100, (now - iconStart) / 1000.0f, eye == 1);
    else renderEye(eye == 1, (Mood)drawVisual, now, open * quirkOpen(eye, now));
    if (progressPct >= 0 && drawVisual < 100) drawProgressRing(progressPct);
    if (settings.xmas && drawVisual != 100 + ICON_FIREWORKS && drawVisual != 100 + ICON_CUSTOM && drawVisual < 300) drawSnow(eye, dtSnow);
    if (curtain > 0.01f) drawLids(eye == 1, CX, CY, (1.0f - curtain) * 135, 0, c565(settings.bgColor));
    selectEye(sym ? 2 : eye);
    spr.pushSprite(0, 0);
    deselect();
  }
}
