// Widok KASETA (prawy ekran): czarna kaseta w stylu klasycznej "Type I" z miętowymi napisami,
// jasną naklejką (stacja + tytuł), szerokim okienkiem i białymi piastami z pomarańczowym zaczepem.
// Gdy radio gra, szpule kręcą się ze stałą prędkością taśmy: w trakcie utworu taśma
// przewija się z lewej szpuli na prawą (nowy utwór albo stacja = przewinięcie od początku).
// Tło rysowane raz, w każdej klatce tylko okienko ze szpulami (sprite w PSRAM).
#pragma once
#include "ekran.h"

namespace kolKas {
  const uint16_t korpus   = 0x18C3;
  const uint16_t brzeg    = 0x39E7;
  const uint16_t mieta    = 0x6E52;   // miętowe napisy
  const uint16_t naklejka = 0xDEDB;
  const uint16_t czerw    = 0xC9E6;
  const uint16_t atrament = 0x2104;
  const uint16_t atr2     = 0x4A49;
  const uint16_t plastik  = 0x9CF3;   // okienko
  const uint16_t zebra    = 0x6B4D;
  const uint16_t ramka    = 0x0841;
  const uint16_t tasma    = 0x10A2;   // nawinięta taśma (prawie czarna)
  const uint16_t tasmaBrz = 0x39E7;
  const uint16_t piasta   = 0xEF7D;
  const uint16_t dziurki  = 0x9CD3;
  const uint16_t pomar    = 0xF363;   // zaczep taśmy
  const uint16_t srodek   = 0xC618;
  const uint16_t srodek2  = 0xE71C;
  const uint16_t dol      = 0x2945;
  const uint16_t kropka   = 0x18E3;
  const uint16_t otwor    = 0x0841;
}

// Okienko i szpule (współrzędne ekranu)
const int KS_OX = 24, KS_OY = 88, KS_OW = 272, KS_OH = 62;
const int KS_X1 = 106, KS_X2 = 214, KS_Y = 119;
const float KS_RMIN = 20, KS_RMAX = 44;
const float KS_DLUGOSC_S = 240;      // zakładana długość utworu [s]
const float KS_PREDKOSC  = 28;       // prędkość taśmy [px/s]

static LGFX_Sprite sprKaseta(&tft2);
static bool     kasetaGotowa = false;
static uint32_t kasetaStart  = 0;    // kiedy zaczął się utwór
static uint32_t kasetaOstatnio = 0;
static float    kasKat1 = 0, kasKat2 = 0;

// Nowy utwór / stacja: taśma od początku
inline void kasetaOdPoczatku() { kasetaStart = millis(); }

inline void kasetaPromienie(float& r1, float& r2) {
  float t = (millis() - kasetaStart) / 1000.0f;
  float p = fmodf(t, KS_DLUGOSC_S) / KS_DLUGOSC_S;
  float d = KS_RMAX * KS_RMAX - KS_RMIN * KS_RMIN;
  r1 = sqrtf(KS_RMAX * KS_RMAX - p * d);
  r2 = sqrtf(KS_RMIN * KS_RMIN + p * d);
}

inline void kasetaSzpula(int cx, int cy, float rPack, float kat) {
  auto& s = sprKaseta;
  s.fillCircle(cx, cy, (int)rPack, kolKas::tasma);
  s.drawCircle(cx, cy, (int)rPack, kolKas::tasmaBrz);
  s.drawCircle(cx, cy, (int)rPack - 5, kolKas::kropka);
  s.fillCircle(cx, cy, 19, kolKas::piasta);         // biała piasta
  for (int i = 0; i < 12; i++) {                    // wieniec dziurek
    float a = kat + i * PI / 6;
    s.fillCircle(cx + 15 * cosf(a), cy + 15 * sinf(a), 2, kolKas::dziurki);
  }
  float st = kat * 180 / PI;                        // pomarańczowy zaczep
  s.fillArc(cx, cy, 12, 18, st + 8, st + 40, kolKas::pomar);
  s.fillCircle(cx, cy, 11, kolKas::srodek);
  s.drawCircle(cx, cy, 11, kolKas::dziurki);
  s.fillCircle(cx, cy, 7, kolKas::srodek2);
  for (int i = 0; i < 6; i++) {                     // zęby piasty
    float a = kat + i * PI / 3;
    s.fillCircle(cx + 9 * cosf(a), cy + 9 * sinf(a), 1, kolKas::piasta);
  }
}

inline void kasetaKlatkaOkna() {
  float r1, r2;
  kasetaPromienie(r1, r2);
  auto& s = sprKaseta;
  s.fillScreen(kolKas::plastik);
  kasetaSzpula(KS_X1 - KS_OX, KS_Y - KS_OY, r1, kasKat1);
  kasetaSzpula(KS_X2 - KS_OX, KS_Y - KS_OY, r2, kasKat2);
  const int zebra[6] = {148, 152, 156, 164, 168, 172};   // żeberka okienka
  for (int x : zebra) s.drawFastVLine(x - KS_OX, 0, KS_OH, kolKas::zebra);
  s.drawFastVLine(160 - KS_OX, 0, KS_OH, kolKas::ramka);
  s.pushSprite(KS_OX, KS_OY);
}

// Napisy na naklejce (stacja + tytuł)
inline void rysujNaklejke(const char* stacja, const String& tytul) {
  tft2.fillRoundRect(22, 52, 276, 32, 3, kolKas::naklejka);
  tft2.setFont(&fonts::FreeSansBold9pt7b);
  tft2.setTextDatum(middle_left);
  tft2.setTextColor(kolKas::czerw);
  tft2.drawString("A", 30, 61);
  tft2.setTextColor(kolKas::atrament);
  tft2.setClipRect(48, 52, 180, 18);
  tft2.drawString(bezOgonkow(stacja), 48, 61);
  tft2.clearClipRect();
  tft2.setFont(&fonts::Font0);
  tft2.setTextColor(kolKas::czerw);
  tft2.setTextDatum(middle_right);
  tft2.drawString("NR  ON  OFF", 292, 61);

  String t = bezOgonkow(tytul);
  tft2.setFont(&fonts::Font2);
  tft2.setTextColor(kolKas::atr2);
  bool dlugi = tft2.textWidth(t) > 260;
  tft2.setTextDatum(dlugi ? middle_left : middle_center);
  tft2.setClipRect(30, 70, 260, 14);
  tft2.drawString(t, dlugi ? 30 : E_W / 2, 76);
  tft2.clearClipRect();
}

// Pełne narysowanie widoku
inline void rysujKasete(const char* stacja, const String& tytul) {
  if (!kasetaGotowa) {
    sprKaseta.setPsram(true);
    sprKaseta.setColorDepth(16);
    sprKaseta.createSprite(KS_OW, KS_OH);
    kasetaGotowa = true;
  }
  wyczyscTresc2();
  // Korpus i górne napisy
  tft2.fillRoundRect(10, 24, 300, 177, 6, kolKas::korpus);
  tft2.drawRoundRect(10, 24, 300, 177, 6, kolKas::brzeg);
  tft2.fillTriangle(20, 42, 28, 42, 24, 35, kolKas::mieta);
  tft2.setTextColor(kolKas::mieta);
  tft2.setTextDatum(middle_left);
  tft2.setFont(&fonts::FreeSansBold12pt7b);
  tft2.drawString("C-90", 34, 38);
  tft2.setFont(&fonts::Font0);
  tft2.drawString("TYPE I (NORMAL)", 94, 33);
  tft2.drawString("BIAS 120us EQ", 94, 44);
  tft2.setFont(&fonts::FreeSansBold9pt7b);
  tft2.setTextDatum(middle_right);
  tft2.drawString("SPARROW", 300, 38);
  // Naklejka
  rysujNaklejke(stacja, tytul);
  // Ramka okienka
  tft2.drawRoundRect(KS_OX - 1, KS_OY - 1, KS_OW + 2, KS_OH + 2, 3, kolKas::ramka);
  // Dolna część z otworami na głowicę
  tft2.fillTriangle(66, 201, 80, 158, 80, 201, kolKas::dol);
  tft2.fillRect(80, 158, 160, 43, kolKas::dol);
  tft2.fillTriangle(240, 158, 254, 201, 240, 201, kolKas::dol);
  for (int y = 162; y < 199; y += 3)
    for (int x = 84; x < 237; x += 3) tft2.drawPixel(x, y, kolKas::kropka);
  tft2.fillCircle(96, 186, 5, kolKas::otwor);
  tft2.fillCircle(224, 186, 5, kolKas::otwor);
  tft2.fillRoundRect(124, 180, 14, 12, 4, kolKas::otwor);
  tft2.fillRoundRect(182, 180, 14, 12, 4, kolKas::otwor);
  // Litera strony
  tft2.drawRoundRect(18, 166, 24, 24, 2, kolKas::brzeg);
  tft2.setFont(&fonts::FreeSansBold12pt7b);
  tft2.setTextColor(kolKas::brzeg);
  tft2.setTextDatum(middle_center);
  tft2.drawString("A", 30, 178);
  // Szpule
  kasetaOstatnio = millis();
  kasetaKlatkaOkna();
}

// Wołać w pętli, gdy widok jest na ekranie. gra = false -> szpule stoją.
inline void animujKasete(bool gra) {
  uint32_t t = millis();
  if (t - kasetaOstatnio < 50) return;              // ok. 20 klatek/s
  float dt = min(0.2f, (t - kasetaOstatnio) / 1000.0f);
  kasetaOstatnio = t;
  if (!gra) { kasetaStart += (uint32_t)(dt * 1000); return; }   // pauza: taśma stoi
  float r1, r2;
  kasetaPromienie(r1, r2);
  kasKat1 += dt * KS_PREDKOSC / r1;
  kasKat2 += dt * KS_PREDKOSC / r2;
  kasetaKlatkaOkna();
}
