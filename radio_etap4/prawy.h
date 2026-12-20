// PRAWY ekran (wyświetlacz): górny pasek, pasek widoków i rysowanie widoków
// Widoki: ZEGAR, POGODA, ANALIZATOR, VU, KASETA (kolejność jak w enum Widok w stan.h)
#pragma once
#include "ekran.h"
#include "stan.h"
#include "widoki.h"
#include "kaseta.h"
#include "analizator.h"
#include "pogoda.h"

// Górny pasek: grająca (albo wybierana) stacja + aktualna pogoda
inline void rysujNaglowekPrawy(const char* nazwa, bool wybierana) {
  tft2.fillRect(0, 0, 236, H_PASEK, kol::pasek);
  tft2.setFont(&fonts::Font2);
  tft2.setTextColor(wybierana ? TFT_WHITE : kol::zolty, kol::pasek);
  tft2.setTextDatum(middle_left);
  tft2.setClipRect(0, 0, 230, H_PASEK);
  tft2.drawString(bezOgonkow(nazwa), 6, H_PASEK / 2);
  tft2.clearClipRect();
  rysujPogodeWPasku();
}

inline int ktoryWidok(int x, int y) { return ktoraZakladka(x, y); }   // -1 = poza paskiem widoków
