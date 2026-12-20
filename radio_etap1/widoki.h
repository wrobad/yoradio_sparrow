// Widoki PRAWEGO ekranu: WSKAŹNIK VU i ZEGAR (rysowane na tft2)
#pragma once
#include "ekran.h"
#include "stan.h"

// =====================================================================
//                         WSKAŹNIK VU
// =====================================================================
// Tarcza 308x164 rysowana raz do sprite'a (w PSRAM); w każdej klatce
// kopiujemy tylko obszar igieł, dorysowujemy igły i wysyłamy na ekran.
static LGFX_Sprite sprTarcza(&tft2);
static LGFX_Sprite sprIgly(&tft2);
const int VU_X = 6, VU_Y = 24, VU_W = 308, VU_H = 164;
const int VU_CX = 154, VU_CY = 172, VU_R = 120;     // oś igieł (współrzędne tarczy)
const int IG_X = 50, IG_Y = 40, IG_W = 208, IG_H = 124;
static bool  tarczaGotowa = false;
static float igla = -50;
static int   ostatniPeak = -1;

inline void punktVU(float a, float r, float& x, float& y) {
  float t = a * DEG_TO_RAD;
  x = VU_CX + r * sinf(t);
  y = VU_CY - r * cosf(t);
}

inline void przygotujTarcze() {
  sprTarcza.setPsram(true);
  sprTarcza.setColorDepth(16);
  sprTarcza.createSprite(VU_W, VU_H);
  sprIgly.setPsram(true);
  sprIgly.setColorDepth(16);
  sprIgly.createSprite(IG_W, IG_H);

  auto& s = sprTarcza;
  s.fillScreen(TFT_BLACK);
  s.fillRoundRect(0, 0, VU_W, VU_H, 10, kol::krem);
  s.drawRoundRect(0, 0, VU_W, VU_H, 10, kol::bursztyn);

  // Łuk skali i czerwona strefa (0 .. +3 dB)
  s.fillArc(VU_CX, VU_CY, VU_R, VU_R - 1, 270 - 50, 270 + 50, kol::linia);
  s.fillArc(VU_CX, VU_CY, VU_R + 7, VU_R + 2, 270 + 22, 270 + 50, kol::widmoCzer);

  // Drobne kreski co 5°
  for (int a = -50; a <= 50; a += 5) {
    float x1, y1, x2, y2;
    punktVU(a, VU_R, x1, y1); punktVU(a, VU_R + 5, x2, y2);
    s.drawLine(x1, y1, x2, y2, kol::szary);
  }

  // Główne kreski i opisy: {wartość dB, kąt}
  const int skala[][2] = {{-20, -50}, {-10, -31}, {-7, -20}, {-5, -10}, {-3, 2},
                          {-2, 9}, {-1, 15}, {0, 22}, {1, 31}, {2, 40}, {3, 50}};
  s.setFont(&fonts::Font2);
  s.setTextDatum(middle_center);
  for (auto& p : skala) {
    int v = p[0], a = p[1];
    uint16_t c = v > 0 ? kol::ciemnyCzer : kol::linia;
    float x1, y1, x2, y2, lx, ly;
    punktVU(a, VU_R, x1, y1); punktVU(a, VU_R + 11, x2, y2); punktVU(a, VU_R + 21, lx, ly);
    s.drawWideLine(x1, y1, x2, y2, 0.8f, c);
    if (v == -2 || v == -1) continue;              // bez opisu, tylko kreska
    char buf[5];
    snprintf(buf, sizeof(buf), v > 0 ? "+%d" : "%d", v);
    s.setTextColor(c);
    s.drawString(buf, lx, ly);
  }

  s.setFont(&fonts::FreeSansBold12pt7b);
  s.setTextColor(kol::szary);
  s.drawString("VU", VU_CX, 126);

  s.setFont(&fonts::Font2);
  s.setTextDatum(middle_left);
  s.setTextColor(kol::szary);
  s.drawString("PEAK", 32, 16);
  s.setTextDatum(middle_right);
  s.drawString("dB", VU_W - 14, 16);

  s.fillRect(122, 154, 64, 10, kol::linia);       // osłona osi igieł
  tarczaGotowa = true;
}

inline float vuNaKat(uint8_t v) { return -50.0f + v * 100.0f / 255.0f; }

inline void rysujIgly(bool wymus = false) {
  static uint32_t t0 = 0;
  if (!wymus && (!vuNowe || millis() - t0 < 40)) return;   // max 25 klatek/s
  t0 = millis();
  vuNowe = false;

  // Jedna igła: średnia z obu kanałów
  igla += (vuNaKat((vuL + vuP) / 2) - igla) * 0.5f;

  sprTarcza.pushSprite(&sprIgly, -IG_X, -IG_Y);     // tło z tarczy
  float px = VU_CX - IG_X, py = VU_CY - IG_Y;
  float t  = igla * DEG_TO_RAD;
  sprIgly.drawWideLine(px, py, px + (VU_R + 6) * sinf(t), py - (VU_R + 6) * cosf(t), 1.0f, kol::linia);
  sprIgly.fillRect(122 - IG_X, 154 - IG_Y, 64, 10, kol::linia);
  sprIgly.pushSprite(VU_X + IG_X, VU_Y + IG_Y);

  // Lampka przesterowania
  int peak = (max(vuSzczytL, vuSzczytP) > 235) ? 1 : 0;
  if (peak != ostatniPeak || wymus) {
    ostatniPeak = peak;
    tft2.fillCircle(VU_X + 22, VU_Y + 16, 4, peak ? kol::widmoCzer : kol::bordo);
  }
}

inline void rysujStopkeVU(const char* nazwa, const String& tyt) {
  tft2.fillRect(0, 190, E_W, 15, TFT_BLACK);
  tft2.setFont(&fonts::Font2);
  tft2.setTextDatum(middle_left);
  tft2.setTextColor(kol::zolty);
  String n = bezOgonkow(nazwa);
  tft2.drawString(n, 8, 197);
  int x0 = 8 + tft2.textWidth(n) + 12;
  tft2.setTextColor(kol::szary);
  tft2.setTextDatum(middle_right);
  tft2.setClipRect(x0, 190, E_W - 8 - x0, 15);
  tft2.drawString(bezOgonkow(tyt), E_W - 8, 197);
  tft2.clearClipRect();
}

inline void rysujVU(const char* nazwa, const String& tyt) {
  if (!tarczaGotowa) przygotujTarcze();
  wyczyscTresc2();
  sprTarcza.pushSprite(VU_X, VU_Y);
  ostatniPeak = -1;
  rysujIgly(true);
  rysujStopkeVU(nazwa, tyt);
}

// =====================================================================
//                              ZEGAR
// =====================================================================
static const char* DNI[]   = {"niedziela", "poniedzialek", "wtorek", "sroda", "czwartek", "piatek", "sobota"};
static const char* MIESC[] = {"stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca",
                              "sierpnia", "wrzesnia", "pazdziernika", "listopada", "grudnia"};
static int zegMin = -1, zegSek = -1, zegDzien = -1;

inline void rysujStopkeZegara(const char* nazwa, int glos) {
  tft2.fillRect(0, 170, E_W, 30, TFT_BLACK);
  tft2.fillTriangle(56, 178, 56, 190, 66, 184, kol::zolty);
  tft2.setFont(&fonts::FreeSansBold9pt7b);
  tft2.setTextColor(kol::zolty);
  tft2.setTextDatum(middle_left);
  tft2.setClipRect(74, 170, 160, 30);
  tft2.drawString(bezOgonkow(nazwa), 74, 184);
  tft2.clearClipRect();
  char buf[10];
  snprintf(buf, sizeof(buf), "vol %d", glos);
  tft2.setFont(&fonts::Font2);
  tft2.setTextColor(kol::szary, TFT_BLACK);
  tft2.setTextDatum(middle_right);
  tft2.drawString(buf, 264, 184);
}

inline void rysujZegar(bool pelny, const char* nazwa, int glos) {
  if (pelny) {
    wyczyscTresc2();
    zegMin = zegSek = zegDzien = -1;
    tft2.drawFastHLine(40, 162, 240, kol::linia);
    rysujStopkeZegara(nazwa, glos);
  }
  struct tm t;
  if (!getLocalTime(&t, 0)) {
    if (pelny) {
      tft2.setFont(&fonts::Font8);
      tft2.setTextColor(kol::szary, TFT_BLACK);
      tft2.setTextDatum(middle_center);
      tft2.drawString("--:--", 140, 88);
    }
    return;
  }
  char buf[40];
  if (t.tm_min != zegMin) {
    zegMin = t.tm_min;
    snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
    tft2.fillRect(8, 46, 258, 82, TFT_BLACK);
    tft2.setFont(&fonts::Font8);
    tft2.setTextColor(TFT_WHITE, TFT_BLACK);
    tft2.setTextDatum(middle_center);
    tft2.drawString(buf, 140, 88);
  }
  if (t.tm_sec != zegSek) {
    zegSek = t.tm_sec;
    snprintf(buf, sizeof(buf), "%02d", t.tm_sec);
    tft2.setFont(&fonts::Font4);
    tft2.setTextColor(kol::szary, TFT_BLACK);
    tft2.setTextDatum(bottom_left);
    tft2.drawString(buf, 272, 120);
  }
  if (t.tm_mday != zegDzien) {
    zegDzien = t.tm_mday;
    snprintf(buf, sizeof(buf), "%s, %d %s %d", DNI[t.tm_wday], t.tm_mday, MIESC[t.tm_mon], t.tm_year + 1900);
    tft2.fillRect(0, 132, E_W, 24, TFT_BLACK);
    tft2.setFont(&fonts::FreeSans9pt7b);
    tft2.setTextColor(kol::jasnyNieb);
    tft2.setTextDatum(middle_center);
    tft2.drawString(buf, E_W / 2, 144);
  }
}

