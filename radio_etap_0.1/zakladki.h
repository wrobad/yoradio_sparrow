// Zakładki LEWEGO ekranu: LISTA STACJI, ULUBIONE, USTAWIENIA
// (zakładka RADIO jest w ekran.h, KOREKTOR w korektor.h)
#pragma once
#include "ekran.h"
#include "stan.h"

// =====================================================================
//                          LISTA STACJI
// =====================================================================
const int Y_LISTY = 22, H_WIERSZA = 22, WIERSZY = 8;
const int SZER_LISTY = 312;
int listaGora = 0;          // indeks wpisu w pierwszym widocznym wierszu

// Przewiń tak, żeby wpis był widoczny (z nagłówkiem grupy, jeśli się da)
// Gdy wpis wychodzi poza ekran, lista przeskakuje tak, żeby był na środku
// (przy kręceniu enkoderem pełne przerysowanie co kilka kroków, nie przy każdym).
inline void listaPokazWpis(int wpis) {
  if (wpis < listaGora || wpis >= listaGora + WIERSZY) listaGora = wpis - WIERSZY / 2 + 1;
  listaGora = constrain(listaGora, 0, max(0, LICZBA_WPISOW - WIERSZY));
}
inline void listaPokazStacje(int n) { if (n >= 0 && n < liczbaStacji) listaPokazWpis(wpisStacji[n]); }

inline void listaPrzewin(int oIle) {
  listaGora = constrain(listaGora + oIle, 0, max(0, LICZBA_WPISOW - WIERSZY));
}

inline void rysujWierszListy(int r, int grajacy, int wybierany) {
  int e = listaGora + r;
  int y = Y_LISTY + r * H_WIERSZA;
  if (e >= LICZBA_WPISOW) { tft.fillRect(0, y, SZER_LISTY, H_WIERSZA, TFT_BLACK); return; }

  int n = nrWpisu[e];
  if (n < 0) {                                  // nagłówek grupy
    tft.fillRect(0, y, SZER_LISTY, H_WIERSZA, TFT_BLACK);
    tft.fillRect(0, y + 2, SZER_LISTY, H_WIERSZA - 4, kol::naglowek);
    String s = bezOgonkow(STACJE[e].nazwa);
    s.toUpperCase();
    tft.setFont(&fonts::Font2);
    tft.setTextColor(kol::morski);
    tft.setTextDatum(middle_left);
    tft.drawString(s, 8, y + H_WIERSZA / 2);
    return;
  }

  bool graj = (n == grajacy);
  bool wyb  = (n == wybierany);
  uint16_t tlo = graj ? kol::pasek : (wyb ? kol::linia : TFT_BLACK);
  tft.fillRect(0, y, SZER_LISTY, H_WIERSZA, tlo);
  if (wyb) tft.drawRect(0, y, SZER_LISTY, H_WIERSZA, TFT_WHITE);

  char nr[6];
  snprintf(nr, sizeof(nr), "%d", n + 1);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(graj ? kol::zolty : kol::szary);
  tft.setTextDatum(middle_left);
  tft.drawString(nr, 6, y + H_WIERSZA / 2);

  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(graj ? kol::zolty : (wyb ? TFT_WHITE : kol::tekst));
  tft.setClipRect(32, y, SZER_LISTY - 54, H_WIERSZA);
  tft.drawString(bezOgonkow(STACJE[e].nazwa), 32, y + H_WIERSZA / 2);
  tft.clearClipRect();

  if (graj) tft.fillTriangle(SZER_LISTY - 16, y + 5, SZER_LISTY - 16, y + 17, SZER_LISTY - 6, y + 11, kol::zolty);
}

inline void rysujPasekPrzewijania() {
  const int x = 315, y0 = Y_LISTY + 2, h = WIERSZY * H_WIERSZA - 4;
  tft.fillRect(x, y0, 3, h, kol::linia);
  int hs = max(10, h * WIERSZY / max(LICZBA_WPISOW, 1));
  int maxGora = max(1, LICZBA_WPISOW - WIERSZY);
  int ys = y0 + (h - hs) * min(listaGora, maxGora) / maxGora;
  tft.fillRect(x, ys, 3, hs, kol::jasnyNieb);
}

static int listaRysGora = -1, listaRysWyb = -2, listaRysGraj = -2;   // co jest teraz na ekranie

inline void rysujListe(int grajacy, int wybierany) {
  for (int r = 0; r < WIERSZY; r++) rysujWierszListy(r, grajacy, wybierany);
  tft.fillRect(0, Y_LISTY + WIERSZY * H_WIERSZA, E_W, Y_ZAKL - (Y_LISTY + WIERSZY * H_WIERSZA), TFT_BLACK);
  rysujPasekPrzewijania();
  listaRysGora = listaGora; listaRysWyb = wybierany; listaRysGraj = grajacy;
}

inline void rysujWierszStacji(int n, int grajacy, int wybierany) {
  if (n < 0 || n >= liczbaStacji) return;
  int r = wpisStacji[n] - listaGora;
  if (r >= 0 && r < WIERSZY) rysujWierszListy(r, grajacy, wybierany);
}

// Przerysowuje tylko to, co się zmieniło (2 wiersze zamiast całej listy)
inline void odswiezListeOszczednie(int grajacy, int wybierany) {
  if (listaGora != listaRysGora || grajacy != listaRysGraj) {
    rysujListe(grajacy, wybierany);
  } else if (wybierany != listaRysWyb) {
    rysujWierszStacji(listaRysWyb, grajacy, wybierany);
    rysujWierszStacji(wybierany, grajacy, wybierany);
    listaRysWyb = wybierany;
  }
}

// Zwraca nr stacji pod palcem, -1 = nagłówek/puste
inline int listaDotyk(int y) {
  if (y < Y_LISTY || y >= Y_LISTY + WIERSZY * H_WIERSZA) return -1;
  int e = listaGora + (y - Y_LISTY) / H_WIERSZA;
  return (e < LICZBA_WPISOW) ? nrWpisu[e] : -1;
}

// =====================================================================
//                            ULUBIONE
// =====================================================================
const int UL_X[3] = {6, 110, 214}, UL_Y[2] = {26, 116};
const int UL_W = 98, UL_H = 84;

// Tekst w maks. dwóch liniach (dzieli przy spacji najbliżej środka)
inline void tekstDwaWiersze(const String& s, int cx, int cy, int maxW) {
  tft.setTextDatum(middle_center);
  if (tft.textWidth(s) <= maxW) { tft.drawString(s, cx, cy); return; }
  int najl = -1, polowa = s.length() / 2;
  for (int i = 0; i < (int)s.length(); i++)
    if (s[i] == ' ' && (najl < 0 || abs(i - polowa) < abs(najl - polowa))) najl = i;
  if (najl < 0) { tft.drawString(s, cx, cy); return; }
  tft.drawString(s.substring(0, najl), cx, cy - 9);
  tft.drawString(s.substring(najl + 1), cx, cy + 9);
}

inline void rysujUlubione(int grajacy) {
  wyczyscTresc();
  for (int i = 0; i < LICZBA_ULUBIONYCH; i++) {
    int n = ULUBIONE[i] - 1;
    int x = UL_X[i % 3], y = UL_Y[i / 3];
    bool ok  = (n >= 0 && n < liczbaStacji);
    bool akt = ok && n == grajacy;
    if (akt) {
      tft.fillRoundRect(x, y, UL_W, UL_H, 8, kol::pasek);
      tft.drawRoundRect(x, y, UL_W, UL_H, 8, kol::zolty);
      tft.drawRoundRect(x + 1, y + 1, UL_W - 2, UL_H - 2, 7, kol::zolty);
    } else {
      tft.drawRoundRect(x, y, UL_W, UL_H, 8, kol::niebieski);
    }
    char nr[4];
    snprintf(nr, sizeof(nr), "%d", i + 1);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextColor(akt ? kol::zolty : kol::jasnyNieb);
    tft.setTextDatum(middle_center);
    tft.drawString(nr, x + UL_W / 2, y + 24);

    tft.setFont(&fonts::Font2);
    tft.setTextColor(akt ? kol::zolty : kol::tekst);
    tft.setClipRect(x + 3, y + 40, UL_W - 6, UL_H - 42);
    tekstDwaWiersze(ok ? bezOgonkow(nazwaStacji(n)) : String("-"), x + UL_W / 2, y + 60, UL_W - 8);
    tft.clearClipRect();
  }
}

// Zwraca nr stacji z dotkniętego kafelka, -1 = nic
inline int ulubioneDotyk(int x, int y) {
  for (int i = 0; i < LICZBA_ULUBIONYCH; i++) {
    int tx = UL_X[i % 3], ty = UL_Y[i / 3];
    if (x >= tx && x < tx + UL_W && y >= ty && y < ty + UL_H) {
      int n = ULUBIONE[i] - 1;
      return (n >= 0 && n < liczbaStacji) ? n : -1;
    }
  }
  return -1;
}

// =====================================================================
//                     USTAWIENIA I INFORMACJE
// =====================================================================
const int US_SUWAK_X = 100, US_SUWAK_W = 180, US_SUWAK_Y = 140;
const int US_SEN_X[4] = {92, 148, 204, 260}, US_SEN_W[4] = {50, 50, 50, 52};
const int US_SEN_MIN[4] = {0, 15, 30, 60};
const int US_SEN_Y = 164, US_SEN_H = 26;

inline void wierszInfo(int y, const char* etykieta, const String& wartosc, uint16_t kolor) {
  tft.setFont(&fonts::Font2);
  tft.setTextColor(kol::szary, TFT_BLACK);
  tft.setTextDatum(middle_left);
  tft.drawString(etykieta, 8, y);
  tft.setTextColor(kolor, TFT_BLACK);
  tft.setTextDatum(middle_right);
  tft.drawString(wartosc, E_W - 8, y);
}

inline void rysujUstawieniaInfo(const char* kodek, uint32_t bitrate, uint32_t probkowanie,
                                int buforProc, const char* wersja) {
  tft.fillRect(0, 24, E_W, 94, TFT_BLACK);
  int rssi = WiFi.RSSI();
  const char* jakosc = rssi > -55 ? "bardzo dobry" : rssi > -65 ? "dobry" : rssi > -75 ? "sredni" : "slaby";
  uint16_t kSyg = rssi > -65 ? kol::wifiOn : rssi > -75 ? kol::widmoPom : kol::widmoCzer;
  char buf[40];

  wierszInfo(34, "Adres IP", WiFi.localIP().toString(), kol::tekst);
  snprintf(buf, sizeof(buf), "%d dBm  %s", rssi, jakosc);
  wierszInfo(52, "Sygnal Wi-Fi", buf, kSyg);
  if (bitrate > 0)
    snprintf(buf, sizeof(buf), "%s  %u kb/s  %u,%u kHz", kodek ? kodek : "", (unsigned)(bitrate / 1000),
             (unsigned)(probkowanie / 1000), (unsigned)(probkowanie % 1000 / 100));
  else
    snprintf(buf, sizeof(buf), "%s", kodek ? kodek : "-");
  wierszInfo(70, "Strumien", buf, kol::tekst);

  wierszInfo(88, "Bufor", "", kol::tekst);
  tft.drawRect(150, 83, 162, 10, kol::szary);
  tft.fillRect(152, 85, 158 * constrain(buforProc, 0, 100) / 100, 6, kol::niebieski);

  snprintf(buf, sizeof(buf), "Sparrow %s", wersja);
  wierszInfo(106, "Wersja", buf, kol::tekst);
}

inline void rysujJasnoscUst(uint8_t jasnosc) {
  tft.fillRect(0, 126, E_W, 30, TFT_BLACK);
  ikonaSlonce(8, 133, kol::zolty);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(kol::tekst);
  tft.setTextDatum(middle_left);
  tft.drawString("Jasnosc", 28, US_SUWAK_Y);   // obu ekranów
  tft.fillRoundRect(US_SUWAK_X, US_SUWAK_Y - 3, US_SUWAK_W, 6, 3, kol::linia);
  int xk = US_SUWAK_X + US_SUWAK_W * jasnosc / 255;
  tft.fillRoundRect(US_SUWAK_X, US_SUWAK_Y - 3, xk - US_SUWAK_X, 6, 3, kol::zolty);
  tft.fillCircle(xk, US_SUWAK_Y, 7, kol::zolty);
  char buf[6];
  snprintf(buf, sizeof(buf), "%d%%", jasnosc * 100 / 255);
  tft.setTextDatum(middle_right);
  tft.drawString(buf, E_W - 4, US_SUWAK_Y);
}

inline void rysujUsypianieUst(int minuty, int zostalo) {
  tft.fillRect(0, US_SEN_Y - 2, E_W, US_SEN_H + 6, TFT_BLACK);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(kol::tekst);
  tft.setTextDatum(middle_left);
  if (minuty > 0) {
    char buf[16];
    snprintf(buf, sizeof(buf), "Zz %d min", zostalo);
    tft.setTextColor(kol::zolty);
    tft.drawString(buf, 8, US_SEN_Y + US_SEN_H / 2);
  } else {
    tft.drawString("Wylacz za", 8, US_SEN_Y + US_SEN_H / 2);
  }
  const char* opis[4] = {"Wyl.", "15 min", "30 min", "60 min"};
  for (int i = 0; i < 4; i++) {
    bool akt = (US_SEN_MIN[i] == minuty);
    int x = US_SEN_X[i], w = US_SEN_W[i];
    if (akt) tft.fillRoundRect(x, US_SEN_Y, w, US_SEN_H, 5, kol::pasek);
    tft.drawRoundRect(x, US_SEN_Y, w, US_SEN_H, 5, akt ? kol::zolty : kol::niebieski);
    tft.setTextColor(akt ? kol::zolty : kol::jasnyNieb);
    tft.setTextDatum(middle_center);
    tft.drawString(opis[i], x + w / 2, US_SEN_Y + US_SEN_H / 2);
  }
}

inline void rysujUstawienia(const char* kodek, uint32_t bitrate, uint32_t probkowanie, int buforProc,
                            const char* wersja, uint8_t jasnosc, int usypMin, int usypZostalo) {
  wyczyscTresc();
  rysujUstawieniaInfo(kodek, bitrate, probkowanie, buforProc, wersja);
  tft.drawFastHLine(0, 121, E_W, kol::linia);
  rysujJasnoscUst(jasnosc);
  rysujUsypianieUst(usypMin, usypZostalo);
}

// Dotyk w ustawieniach: 1 = suwak jasności (wartosc 10..255), 2 = usypianie (wartosc = minuty), 0 = nic
inline int ustawieniaDotyk(int x, int y, int& wartosc) {
  if (y >= US_SUWAK_Y - 14 && y <= US_SUWAK_Y + 14 && x >= US_SUWAK_X - 10 && x <= US_SUWAK_X + US_SUWAK_W + 10) {
    wartosc = constrain((x - US_SUWAK_X) * 255 / US_SUWAK_W, 10, 255);
    return 1;
  }
  if (y >= US_SEN_Y - 3 && y <= US_SEN_Y + US_SEN_H + 3) {
    for (int i = 0; i < 4; i++)
      if (x >= US_SEN_X[i] && x < US_SEN_X[i] + US_SEN_W[i]) { wartosc = US_SEN_MIN[i]; return 2; }
  }
  return 0;
}
