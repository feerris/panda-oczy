#include "eyes.h"
#include <TFT_eSPI.h>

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
void eyesShowMood(Mood m, uint32_t ms) {
  if (m >= MOOD_COUNT) return;
  pendingTempMs = ms;
  pendingTemp = m;
}
void eyesBlink() { pendingBlink = true; }
void eyesWink() { pendingWink = true; }
void eyesShowIcon(int icon, uint32_t ms) {
  if (icon < 0 || icon >= ICON_COUNT) return;
  pendingIconMs = ms;
  pendingIcon = icon;
}
void eyesLookAt(float x, float y, uint32_t ms) {
  pendingLookX = constrain(x, -1.0f, 1.0f);
  pendingLookY = constrain(y, -1.0f, 1.0f);
  pendingLookMs = ms;
  pendingLook = true;
}
void eyesRequestRotation() { pendingRotation = true; }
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
  if (!spr.createSprite(W, H)) {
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
    default:           eyeKawaii(cx, cy, R, P, irisRGB); break;
  }

  if (openness < 0.999f || slant != 0) {
    float half = (R + 14) * max(openness, 0.0f);
    drawLids(right, cx, cy, half, slant, bg, settings.eyeStyle == STYLE_ROBOT);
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

static void drawIcon(int icon, float tm, bool right) {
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
      uint16_t body = c565(0x5A6270);
      spr.fillRoundRect(80, 52 + by, 80, 45, 6, white);                 // papier z góry
      spr.fillRoundRect(42, 90 + by, 156, 72, 14, body);                // korpus
      spr.fillRoundRect(58, 150 + by, 124, 50, 6, white);               // wydruk
      thick(95, 175 + by, 113, 190 + by, 7, c565(0x2ECC71));            // ✓
      thick(113, 190 + by, 148, 160 + by, 7, c565(0x2ECC71));
      spr.fillCircle(176, 110 + by, 6, c565(mixRGB(0x2ECC71, 0x000000, 1 - pulse)));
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
  if (pendingIcon >= 0) {
    curIcon = pendingIcon;
    pendingIcon = -1;
    iconStart = now;
    iconUntil = now + pendingIconMs;
  }
  if (curIcon >= 0 && (int32_t)(now - iconUntil) >= 0) curIcon = -1;

  // co ma być widać: mina albo ikona (100+)
  int visual = curIcon >= 0 ? 100 + curIcon : (int)m;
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

  for (int eye = 0; eye < 2; eye++) {
    eyeAdjX = quirkCross(eye, now);
    if (drawVisual >= 100) drawIcon(drawVisual - 100, (now - iconStart) / 1000.0f, eye == 1);
    else renderEye(eye == 1, (Mood)drawVisual, now, open * quirkOpen(eye, now));
    if (curtain > 0.01f) drawLids(eye == 1, CX, CY, (1.0f - curtain) * 135, 0, c565(settings.bgColor));
    selectEye(eye);
    spr.pushSprite(0, 0);
    deselect();
  }
}
