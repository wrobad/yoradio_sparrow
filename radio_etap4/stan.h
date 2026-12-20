// Wspólny stan radia: lista stacji, zakładki, tryby, dane audio
#pragma once
#include <Arduino.h>

// ---------- Lista stacji ----------
struct Stacja { const char* nazwa; const char* url; };
#define GRUPA(nazwa) {nazwa, nullptr}      // nagłówek grupy na liście (nie jest stacją)

#if __has_include("stacje.h")
  #include "stacje.h"
#else
  #include "stacje_przyklad.h"
#endif

#ifndef ULUBIONE_ZDEFINIOWANE
const int ULUBIONE[] = {1, 2, 3, 4, 5, 6};  // numery stacji (jak na liście, od 1)
#endif

const int LICZBA_WPISOW     = sizeof(STACJE) / sizeof(STACJE[0]);
const int LICZBA_ULUBIONYCH = min((int)(sizeof(ULUBIONE) / sizeof(ULUBIONE[0])), 6);

int     liczbaStacji = 0;              // same stacje, bez nagłówków grup
int16_t wpisStacji[LICZBA_WPISOW];     // nr stacji   -> indeks w STACJE
int16_t nrWpisu[LICZBA_WPISOW];        // indeks wpisu -> nr stacji albo -1 (nagłówek)

inline void przygotujListe() {
  liczbaStacji = 0;
  for (int i = 0; i < LICZBA_WPISOW; i++) {
    if (STACJE[i].url) { nrWpisu[i] = liczbaStacji; wpisStacji[liczbaStacji++] = i; }
    else               { nrWpisu[i] = -1; }
  }
}
inline const char* nazwaStacji(int n) { return STACJE[wpisStacji[n]].nazwa; }
inline const char* urlStacji(int n)   { return STACJE[wpisStacji[n]].url; }
inline const char* grupaNazwa(int n) {             // nazwa grupy, do której należy stacja
  if (n < 0 || n >= liczbaStacji) return "";
  for (int e = wpisStacji[n]; e >= 0; e--) if (nrWpisu[e] < 0) return STACJE[e].nazwa;
  return "";
}

// ---------- Zakładki i tryby ----------
// Lewy ekran (sterowanie)
enum Zakladka { Z_RADIO, Z_LISTA, Z_ULUBIONE, Z_KOREKTOR, Z_USTAWIENIA, LICZBA_ZAKLADEK };
// Prawy ekran (wyświetlacz)
enum Widok { W_ZEGAR, W_POGODA, W_ANALIZATOR, W_VU, W_KASETA, LICZBA_WIDOKOW };
// Pokrętło: zwykle głośność, po długim wciśnięciu wybór stacji
enum TrybEnkodera { TRYB_GLOSNOSC, TRYB_STACJE };

int      zakladka        = Z_RADIO;
int      widok           = W_ZEGAR;
int      stacja          = 0;
int      glosnosc        = 10;        // 0..21
bool     pauza           = false;
bool     wyciszony       = false;
String   tytul           = "";

TrybEnkodera trybEnk     = TRYB_GLOSNOSC;
uint32_t tEnkoder        = 0;
int      wybieranaStacja = -1;        // -1 = nie przewijamy
uint32_t tWyboru         = 0;
bool     toastWidoczny   = false;     // okienko na wierzchu zakładki
uint32_t toastKoniec     = 0;         // kiedy schować chwilowe okienko (0 = nie chować samo)

// Wyłącznik czasowy
int      usypianieMin    = 0;         // 0 = wyłączony
uint32_t usypianieStart  = 0;
bool     uspiony         = false;
uint8_t  jasnoscPrzedSnem = 200;

// Wskaźnik VU (0..255) z biblioteki audio
uint8_t  vuL = 0, vuP = 0, vuSzczytL = 0, vuSzczytP = 0;
bool     vuNowe = false;
