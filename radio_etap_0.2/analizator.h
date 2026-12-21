// Widok ANALIZATOR (prawy ekran): duży analizator widma w stylu Technics
// 15 pasm x 23 segmenty: jasnoniebieskie, 4 górne czerwone, przygaszona siatka,
// czerwony szczyt zawieszany na chwilę. Rysowane są tylko zmienione segmenty.
#pragma once
#include "ekran.h"          // widmo[] z biblioteki audio, tft2

const int AN_PASM   = 15;
const int AN_SEG    = 23;
const int AN_CZERW  = 4;          // ile górnych segmentów jest czerwonych
const int AN_SEG_W  = 17, AN_SEG_H = 5, AN_KROK_X = 21, AN_KROK_Y = 7;
const int AN_X0     = 6;          // lewy brzeg pierwszego słupka
const int AN_DOL    = 188;        // dolna krawędź najniższego segmentu
const uint32_t AN_ZAWIS_MS = 600; // jak długo szczyt wisi
const uint32_t AN_OPAD_MS  = 50;  // co ile szczyt opada o segment

namespace kolAn {
  const uint16_t niebieski  = 0x6E9F;   // #6FD3FF
  const uint16_t czerwony   = 0xF9C6;   // #FF3B30
  const uint16_t siatkaNieb = 0x00C4;   // przygaszone
  const uint16_t siatkaCzer = 0x2820;
}

static uint8_t  anPoziom[AN_PASM];      // aktualna wysokość słupka (segmenty)
static uint8_t  anSzczyt[AN_PASM];
static uint32_t anSzczytCzas[AN_PASM];
static uint8_t  anRys[AN_PASM];         // co jest narysowane
static int8_t   anRysSzczyt[AN_PASM];

inline int anX(int i) { return AN_X0 + i * AN_KROK_X; }
inline int anY(int j) { return AN_DOL - (j + 1) * AN_KROK_Y + (AN_KROK_Y - AN_SEG_H); }   // j = 0 na dole

inline uint16_t anKolor(int j, bool zapalony) {
  bool czerw = j >= AN_SEG - AN_CZERW;
  if (zapalony) return czerw ? kolAn::czerwony : kolAn::niebieski;
  return czerw ? kolAn::siatkaCzer : kolAn::siatkaNieb;
}

inline void anSegment(int i, int j, uint16_t c) { tft2.fillRect(anX(i), anY(j), AN_SEG_W, AN_SEG_H, c); }

// Pełne narysowanie widoku (po przełączeniu na niego)
inline void rysujAnalizator() {
  wyczyscTresc2();
  tft2.startWrite();
  for (int i = 0; i < AN_PASM; i++) {
    anRys[i] = 0;
    anRysSzczyt[i] = -1;
    for (int j = 0; j < AN_SEG; j++) anSegment(i, j, anKolor(j, false));
  }
  tft2.endWrite();
  // Opisy częstotliwości pod wybranymi pasmami
  const struct { int pasmo; const char* opis; } opisy[] = {{0, "30"}, {3, "120"}, {6, "500"}, {9, "2k"}, {12, "8k"}, {14, "16k"}};
  tft2.setFont(&fonts::Font0);
  tft2.setTextColor(kol::szary, TFT_BLACK);
  tft2.setTextDatum(middle_center);
  for (auto& o : opisy) tft2.drawString(o.opis, anX(o.pasmo) + AN_SEG_W / 2, 197);
}

// Liczenie poziomów - wołać zawsze (także gdy widok jest schowany), żeby szczyty były aktualne.
// cisza = true -> słupki opadają do zera (pauza, brak strumienia)
inline void liczAnalizator(bool cisza) {
  uint32_t t = millis();
  for (int i = 0; i < AN_PASM; i++) {
    int cel = cisza ? 0 : (widmo[i] * AN_SEG + 127) / 255;
    int poz = anPoziom[i];
    poz = (cel >= poz) ? cel : poz - 1;          // w górę od razu, w dół płynnie
    anPoziom[i] = poz;
    if (poz >= anSzczyt[i]) { anSzczyt[i] = poz; anSzczytCzas[i] = t; }
    else if (anSzczyt[i] > 0 && t - anSzczytCzas[i] > AN_ZAWIS_MS) {
      anSzczyt[i]--;
      anSzczytCzas[i] = t - AN_ZAWIS_MS + AN_OPAD_MS;
    }
  }
}

// Jedna klatka (wołać często, sama ogranicza się do ~33 kl/s)
inline void klatkaAnalizatora(bool cisza, bool rysuj) {
  static uint32_t t0 = 0;
  if (millis() - t0 < 30) return;
  t0 = millis();
  liczAnalizator(cisza);
  if (!rysuj) return;

  tft2.startWrite();
  for (int i = 0; i < AN_PASM; i++) {
    int poz = anPoziom[i];
    int stary = anRys[i];
    if (poz > stary)      for (int j = stary; j < poz; j++)  anSegment(i, j, anKolor(j, true));
    else if (poz < stary) for (int j = poz; j < stary; j++)  anSegment(i, j, anKolor(j, false));
    anRys[i] = poz;

    int sp = (anSzczyt[i] > poz) ? anSzczyt[i] - 1 : -1;
    if (sp != anRysSzczyt[i]) {
      int stare = anRysSzczyt[i];
      if (stare >= poz && stare >= 0) anSegment(i, stare, anKolor(stare, false));
      if (sp >= 0) anSegment(i, sp, kolAn::czerwony);
      anRysSzczyt[i] = sp;
    }
  }
  tft2.endWrite();
}
