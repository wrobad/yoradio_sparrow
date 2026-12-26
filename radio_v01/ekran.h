// Wspólne elementy ekranów (oba 320x240 poziomo): kolory, ikony, paski zakładek,
// pasek stanu i okienko (toast) lewego ekranu, ekran startowy i zakładka RADIO.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <vector>
#include "lgfx_config.h"

extern LGFX tft;          // lewy ekran - sterowanie
extern LGFX_Prawy tft2;   // prawy ekran - wyświetlacz

// ---------- Kolory (RGB565) ----------
namespace kol {
  const uint16_t pasek      = 0x1105;  // granatowy pasek stanu / podświetlenie
  const uint16_t naglowek   = 0x08C4;  // tło nagłówków grup na liście
  const uint16_t zolty      = 0xFE2E;
  const uint16_t niebieski  = 0x345B;
  const uint16_t jasnyNieb  = 0x85BD;
  const uint16_t morski     = 0x9F19;
  const uint16_t zielonyVol = 0x64C4;
  const uint16_t jasnyZiel  = 0x962B;
  const uint16_t widmoZiel  = 0x1CEE;
  const uint16_t widmoPom   = 0xECE4;
  const uint16_t widmoCzer  = 0xE249;
  const uint16_t szary      = 0x5AEB;
  const uint16_t linia      = 0x2965;
  const uint16_t tekst      = 0xE73C;  // jasnoszary tekst
  const uint16_t wifiOff    = 0x4228;
  const uint16_t wifiOn     = 0x5E54;
  const uint16_t krem       = 0xF718;  // tarcza VU
  const uint16_t bursztyn   = 0xBBA2;
  const uint16_t ciemnyCzer = 0xA165;
  const uint16_t bordo      = 0x78E3;
}

// ---------- Układ ekranu ----------
const int E_W       = 320;
const int H_PASEK   = 20;
const int Y_TRESC   = 20;                 // obszar zakładki: 20..205
const int H_TRESC   = 186;
const int Y_ZAKL    = 206, H_ZAKL = 34;   // pasek zakładek

// Zakładka RADIO (widmo jest teraz na prawym ekranie)
const int Y_GRUPA   = 24,  H_GRUPA  = 16;
const int Y_STACJA  = 40,  H_STACJA = 26;
const int Y_ARTYSTA = 70,  H_ARTYSTA = 19;
const int Y_TYTUL   = 89,  H_TYTUL  = 19;
const int Y_INFO    = 114, H_INFO   = 16;
const int Y_GLOS    = 141, H_GLOS   = 16;
const int Y_PRZYC   = 164, H_PRZYC  = 34;
const int LICZBA_PASM = 15;

// ---------- Polskie znaki -> bez ogonków (do czasu dodania polskich czcionek) ----------
inline char zamienZnak(uint32_t c) {
  switch (c) {
    case 0x104: return 'A'; case 0x105: return 'a';
    case 0x106: return 'C'; case 0x107: return 'c';
    case 0x118: return 'E'; case 0x119: return 'e';
    case 0x141: return 'L'; case 0x142: return 'l';
    case 0x143: return 'N'; case 0x144: return 'n';
    case 0x0D3: return 'O'; case 0x0F3: return 'o';
    case 0x15A: return 'S'; case 0x15B: return 's';
    case 0x179: case 0x17B: return 'Z';
    case 0x17A: case 0x17C: return 'z';
    case 0x2018: case 0x2019: return '\'';
    case 0x201C: case 0x201D: return '"';
    case 0x2013: case 0x2014: return '-';
  }
  if (c >= 0xC0 && c <= 0xC5) return 'A';  if (c >= 0xE0 && c <= 0xE5) return 'a';
  if (c >= 0xC8 && c <= 0xCB) return 'E';  if (c >= 0xE8 && c <= 0xEB) return 'e';
  if (c >= 0xCC && c <= 0xCF) return 'I';  if (c >= 0xEC && c <= 0xEF) return 'i';
  if (c >= 0xD2 && c <= 0xD6) return 'O';  if (c >= 0xF2 && c <= 0xF6) return 'o';
  if (c >= 0xD9 && c <= 0xDC) return 'U';  if (c >= 0xF9 && c <= 0xFC) return 'u';
  if (c == 0xC7) return 'C';  if (c == 0xE7) return 'c';
  if (c == 0xD1) return 'N';  if (c == 0xF1) return 'n';
  if (c == 0x0EB) return 'e';                     // ë (Kaszëbë)
  return '?';
}

inline String bezOgonkow(const String& s) {
  String o;
  o.reserve(s.length());
  const uint8_t* p = (const uint8_t*)s.c_str();
  while (*p) {
    uint32_t cp;
    if (*p < 0x80) { o += (char)*p++; continue; }
    if ((*p & 0xE0) == 0xC0 && p[1]) {
      cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F); p += 2;
    } else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
      cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3;
    } else { p++; continue; }           // inne (np. emoji) pomijamy
    o += zamienZnak(cp);
  }
  return o;
}

// ---------- Ikony (rysowane prymitywami) ----------
inline void ikonaGlosnik(int x, int y, uint16_t c) {   // ok. 10x14, (x,y) = lewy górny róg
  tft.fillRect(x, y + 4, 4, 6, c);
  tft.fillTriangle(x + 3, y + 7, x + 10, y, x + 10, y + 14, c);
}
inline void ikonaSlonce(int x, int y, uint16_t c) {    // ok. 14x14
  tft.fillCircle(x + 7, y + 7, 3, c);
  tft.drawCircle(x + 7, y + 7, 6, c);
}

// Ikony zakładek, środek (cx, cy), ok. 20x20
// 0 radio, 1 lista, 2 ulubione, 3 skala, 4 korektor, 5 VU, 6 zegar, 7 ustawienia, 8 analizator, 9 pogoda, 10 kaseta
// 0 radio, 1 lista, 2 ulubione, 3 skala, 4 korektor, 5 VU, 6 zegar, 7 ustawienia
inline void ikonaZakladki(lgfx::LovyanGFX& d, int z, int cx, int cy, uint16_t c) {
  switch (z) {
    case 0: // radio
      d.drawRect(cx - 9, cy - 3, 19, 12, c); d.drawRect(cx - 8, cy - 2, 17, 10, c);
      d.drawCircle(cx - 3, cy + 3, 2, c);
      d.drawFastHLine(cx + 2, cy + 1, 5, c); d.drawFastHLine(cx + 2, cy + 5, 5, c);
      d.drawLine(cx - 5, cy - 3, cx + 4, cy - 9, c); d.drawLine(cx - 4, cy - 3, cx + 5, cy - 9, c);
      break;
    case 1: // lista
      for (int i = -1; i <= 1; i++) {
        d.fillCircle(cx - 7, cy + i * 6, 1, c);
        d.fillRect(cx - 4, cy + i * 6 - 1, 12, 2, c);
      }
      break;
    case 2: { // gwiazdka
      float px[10], py[10];
      for (int i = 0; i < 10; i++) {
        float a = (-90 + i * 36) * DEG_TO_RAD;
        float r = (i % 2 == 0) ? 9 : 3.8;
        px[i] = cx + r * cosf(a); py[i] = cy + 1 + r * sinf(a);
      }
      for (int i = 0; i < 10; i++) { int j = (i + 1) % 10; d.drawLine(px[i], py[i], px[j], py[j], c); }
      break;
    }
    case 3: // skala: podziałka + czerwona wskazówka
      d.fillRect(cx - 10, cy + 4, 21, 2, c);
      for (int i = -8; i <= 8; i += 4) d.fillRect(cx + i, cy + ((i / 4) % 2 ? 0 : -2), 1, ((i / 4) % 2 ? 4 : 6), c);
      d.fillRect(cx + 1, cy - 8, 2, 17, kol::widmoCzer);
      break;
    case 4: // korektor: pionowe suwaki
      for (int i = -1; i <= 1; i++) {
        int x = cx + i * 6;
        d.fillRect(x, cy - 9, 1, 19, c);
        int y = cy + (i == -1 ? -4 : i == 0 ? 3 : -1);
        d.fillRoundRect(x - 2, y - 1, 5, 3, 1, c);
      }
      break;
    case 5: // VU
      d.fillArc(cx, cy + 6, 10, 9, 180, 360, c);
      d.drawWideLine(cx, cy + 6, cx + 5, cy - 3, 1.0f, c);
      d.fillCircle(cx, cy + 6, 2, c);
      break;
    case 6: // zegar
      d.drawCircle(cx, cy, 9, c); d.drawCircle(cx, cy, 8, c);
      d.drawWideLine(cx, cy, cx, cy - 5, 0.8f, c);
      d.drawWideLine(cx, cy, cx + 4, cy + 2, 0.8f, c);
      break;
    case 7: // ustawienia: koło zębate
      for (int i = 0; i < 8; i++) {
        float a = i * 45 * DEG_TO_RAD;
        d.fillCircle(cx + 7.5f * cosf(a), cy + 7.5f * sinf(a), 2, c);
      }
      d.fillCircle(cx, cy, 6, c);
      d.fillCircle(cx, cy, 3, TFT_BLACK);
      break;
    case 8: { // analizator: słupki
      const int h[5] = {7, 13, 10, 16, 5};
      for (int i = 0; i < 5; i++) d.fillRect(cx - 9 + i * 4, cy + 8 - h[i], 3, h[i], c);
      d.drawFastHLine(cx - 10, cy + 9, 21, c);
      break;
    }
    case 10: // kaseta
      d.drawRect(cx - 10, cy - 7, 21, 15, c);
      d.fillCircle(cx - 5, cy - 1, 2, c);
      d.fillCircle(cx + 5, cy - 1, 2, c);
      d.drawFastHLine(cx - 3, cy - 1, 6, c);
      d.drawLine(cx - 6, cy + 7, cx - 4, cy + 4, c);
      d.drawLine(cx + 6, cy + 7, cx + 4, cy + 4, c);
      d.drawFastHLine(cx - 4, cy + 4, 9, c);
      break;
    case 9: // pogoda: słońce za chmurką
      d.fillCircle(cx - 3, cy - 3, 4, kol::zolty);
      for (int i = 0; i < 8; i++) {
        float a = i * 45 * DEG_TO_RAD;
        d.drawLine(cx - 3 + 6 * cosf(a), cy - 3 + 6 * sinf(a), cx - 3 + 8 * cosf(a), cy - 3 + 8 * sinf(a), kol::zolty);
      }
      d.fillCircle(cx + 1, cy + 4, 4, c);
      d.fillCircle(cx + 6, cy + 3, 5, c);
      d.fillRect(cx - 3, cy + 4, 13, 5, c);
      break;
  }
}

// ---------- Paski zakładek (5 pól po 64 px na każdym ekranie) ----------
const int LICZBA_IKON = 5;
const uint8_t IKONY_LEWE[LICZBA_IKON]  = {0, 1, 2, 4, 7};   // Radio, Lista, Ulubione, Korektor, Ustawienia
const uint8_t IKONY_PRAWE[LICZBA_IKON] = {6, 9, 8, 5, 10};  // Zegar, Pogoda, Analizator, VU, Kaseta
inline int xZakladki(int i) { return i * E_W / LICZBA_IKON; }

inline void rysujPasekZakladek(lgfx::LovyanGFX& d, const uint8_t* ikony, int aktywna) {
  d.fillRect(0, Y_ZAKL, E_W, H_ZAKL, TFT_BLACK);
  d.drawFastHLine(0, Y_ZAKL, E_W, kol::linia);
  for (int i = 0; i < LICZBA_IKON; i++) {
    int x = xZakladki(i), w = xZakladki(i + 1) - x;
    bool akt = (i == aktywna);
    if (akt) {
      d.fillRect(x + 1, Y_ZAKL + 1, w - 2, H_ZAKL - 1, kol::pasek);
      d.fillRect(x + 1, Y_ZAKL + 1, w - 2, 2, kol::zolty);
    }
    ikonaZakladki(d, ikony[i], x + w / 2, Y_ZAKL + 18, akt ? kol::zolty : kol::niebieski);
  }
}

inline int ktoraZakladka(int x, int y) {       // -1 = poza paskiem
  if (y < Y_ZAKL - 4) return -1;
  return constrain(x * LICZBA_IKON / E_W, 0, LICZBA_IKON - 1);
}

// ---------- Pasek stanu ----------
static LGFX_Sprite sprPasek(&tft);
static bool sprPasekOk = false;

int pasekRecSek = -1;            // >= 0: trwa nagrywanie (sekundy) - pokazywane na pasku
bool pasekPlik  = false;          // gra nagranie z karty

inline void rysujPasekStanu(int nr, int ile, const char* kodek, uint32_t bitrate, bool pauza, int usypianieZostalo, bool wycisz = false) {
  char buf[24];
  if (!sprPasekOk) {                             // rysujemy w pamięci i wysyłamy naraz - bez migania
    sprPasek.setPsram(true); sprPasek.setColorDepth(16);
    sprPasekOk = sprPasek.createSprite(E_W, H_PASEK) != nullptr;
  }
  lgfx::LovyanGFX& d = sprPasekOk ? (lgfx::LovyanGFX&)sprPasek : (lgfx::LovyanGFX&)tft;
  d.fillRect(0, 0, E_W, H_PASEK, kol::pasek);
  d.setFont(&fonts::Font2);

  struct tm t;
  if (getLocalTime(&t, 0)) strftime(buf, sizeof(buf), "%H:%M", &t);
  else strcpy(buf, "--:--");
  d.setTextColor(TFT_WHITE, kol::pasek);
  d.setTextDatum(middle_left);
  d.drawString(buf, 6, H_PASEK / 2);

  if (wycisz)           snprintf(buf, sizeof(buf), "WYCISZONE");
  else if (pauza)       snprintf(buf, sizeof(buf), "PAUZA");
  else if (bitrate > 0) snprintf(buf, sizeof(buf), "%s %uk", kodek ? kodek : "", (unsigned)(bitrate / 1000));
  else                  snprintf(buf, sizeof(buf), "%s", kodek ? kodek : "");
  d.setTextColor((pauza || wycisz) ? kol::zolty : kol::jasnyNieb, kol::pasek);
  d.setTextDatum(middle_center);
  if (pasekRecSek >= 0) {                        // nagrywanie: czerwone REC z czasem
    snprintf(buf, sizeof(buf), "REC %d:%02d", pasekRecSek / 60, pasekRecSek % 60);
    if (pasekRecSek >= 3600) snprintf(buf, sizeof(buf), "REC %dh%02d", pasekRecSek / 3600, pasekRecSek / 60 % 60);
    d.fillCircle(92, H_PASEK / 2, 4, (pasekRecSek % 2) ? kol::widmoCzer : kol::ciemnyCzer);
    d.setTextColor(kol::widmoCzer, kol::pasek);
  } else if (pasekPlik && !pauza && !wycisz) {
    strcpy(buf, "NAGRANIE");
    d.setTextColor(kol::morski, kol::pasek);
  }
  d.drawString(buf, 130, H_PASEK / 2);

  if (usypianieZostalo > 0) {                    // wyłącznik czasowy
    snprintf(buf, sizeof(buf), "Zz%d", usypianieZostalo);
    d.setTextColor(kol::zolty, kol::pasek);
    d.drawString(buf, 195, H_PASEK / 2);
  }

  snprintf(buf, sizeof(buf), "%d/%d", nr + 1, ile);
  d.setTextColor(kol::morski, kol::pasek);
  d.drawString(buf, 250, H_PASEK / 2);

  int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : -127;
  int kreski = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : rssi > -85 ? 1 : 0;
  for (int i = 0; i < 4; i++) {
    int h = 4 + i * 4;
    d.fillRect(290 + i * 6, 17 - h, 4, h, i < kreski ? kol::wifiOn : kol::wifiOff);
  }
  if (sprPasekOk) sprPasek.pushSprite(0, 0);
}

inline void wyczyscTresc()  { tft.fillRect(0, Y_TRESC, E_W, H_TRESC, TFT_BLACK); }
inline void wyczyscTresc2() { tft2.fillRect(0, Y_TRESC, E_W, H_TRESC, TFT_BLACK); }

// ---------- Okienko (toast) na wierzchu zakładki ----------
const int TOAST_X = 30, TOAST_Y = 76, TOAST_W = 260, TOAST_H = 64;

inline void toastRamka(uint16_t kolorRamki) {
  tft.fillRoundRect(TOAST_X, TOAST_Y, TOAST_W, TOAST_H, 8, TFT_BLACK);
  tft.drawRoundRect(TOAST_X, TOAST_Y, TOAST_W, TOAST_H, 8, kolorRamki);
  tft.drawRoundRect(TOAST_X + 1, TOAST_Y + 1, TOAST_W - 2, TOAST_H - 2, 7, kolorRamki);
}

inline void toastStacja(int nr, int ile, const char* nazwa) {
  toastRamka(kol::zolty);
  char buf[12];
  snprintf(buf, sizeof(buf), "%d/%d", nr + 1, ile);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(kol::morski);
  tft.setTextDatum(top_center);
  tft.drawString(buf, E_W / 2, TOAST_Y + 8);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(middle_center);
  tft.setClipRect(TOAST_X + 6, TOAST_Y, TOAST_W - 12, TOAST_H);
  tft.drawString(bezOgonkow(nazwa), E_W / 2, TOAST_Y + 40);
  tft.clearClipRect();
}

inline void toastPasek(int wartosc, int maks, bool jasnosc) {
  toastRamka(jasnosc ? kol::zolty : TFT_WHITE);
  uint16_t c = jasnosc ? kol::zolty : kol::zielonyVol;
  tft.setFont(&fonts::Font2);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(top_left);
  tft.drawString(jasnosc ? "Jasnosc" : "Glosnosc", TOAST_X + 14, TOAST_Y + 8);
  char buf[8];
  if (jasnosc) snprintf(buf, sizeof(buf), "%d%%", wartosc * 100 / maks);
  else         snprintf(buf, sizeof(buf), "%d", wartosc);
  tft.setTextDatum(top_right);
  tft.drawString(buf, TOAST_X + TOAST_W - 14, TOAST_Y + 8);
  if (jasnosc) ikonaSlonce(TOAST_X + 12, TOAST_Y + 33, c);
  else         ikonaGlosnik(TOAST_X + 14, TOAST_Y + 33, c);
  int x0 = TOAST_X + 34, w = TOAST_W - 50;
  tft.drawRect(x0, TOAST_Y + 34, w, 12, kol::szary);
  tft.fillRect(x0 + 2, TOAST_Y + 36, (w - 4) * constrain(wartosc, 0, maks) / maks, 8, c);
}

// =====================================================================
//                          ZAKŁADKA RADIO
// =====================================================================

// kolor: żółty = grająca stacja, biały = stacja wybierana enkoderem
inline void rysujNazweStacji(const String& nazwa, uint16_t kolor = kol::zolty) {
  tft.fillRect(0, Y_STACJA, E_W, H_STACJA, TFT_BLACK);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(kolor);
  tft.setTextDatum(middle_left);
  tft.setClipRect(8, Y_STACJA, E_W - 16, H_STACJA);
  tft.drawString(bezOgonkow(nazwa), 8, Y_STACJA + H_STACJA / 2);
  tft.clearClipRect();
}

inline void rysujGrupe(const char* nazwa) {
  tft.fillRect(0, Y_GRUPA, E_W, H_GRUPA, TFT_BLACK);
  String s = bezOgonkow(nazwa);
  s.toUpperCase();
  tft.setFont(&fonts::Font2);
  tft.setTextColor(kol::morski);
  tft.setTextDatum(middle_left);
  tft.drawString(s, 8, Y_GRUPA + H_GRUPA / 2);
}

// Dane strumienia pod tytułem: kodek, bitrate, próbkowanie i zapełnienie bufora
static LGFX_Sprite sprInfo(&tft);
static bool sprInfoOk = false;

inline void rysujInfoStrumienia(const char* kodek, uint32_t bitrate, uint32_t probkowanie, int buforProc) {
  char buf[40];
  if (!sprInfoOk) {                              // rysujemy w pamięci i wysyłamy naraz - bez migania
    sprInfo.setPsram(true); sprInfo.setColorDepth(16);
    sprInfoOk = sprInfo.createSprite(E_W, H_INFO) != nullptr;
  }
  lgfx::LovyanGFX& d = sprInfoOk ? (lgfx::LovyanGFX&)sprInfo : (lgfx::LovyanGFX&)tft;
  const int y0 = sprInfoOk ? 0 : Y_INFO;
  d.fillRect(0, y0, E_W, H_INFO, TFT_BLACK);
  if (bitrate > 0)
    snprintf(buf, sizeof(buf), "%s  %u kb/s  %u,%u kHz", kodek ? kodek : "", (unsigned)(bitrate / 1000),
             (unsigned)(probkowanie / 1000), (unsigned)(probkowanie % 1000 / 100));
  else
    snprintf(buf, sizeof(buf), "%s", kodek ? kodek : "");
  d.setFont(&fonts::Font2);
  d.setTextColor(kol::szary, TFT_BLACK);
  d.setTextDatum(middle_left);
  d.drawString(buf, 8, y0 + H_INFO / 2);
  snprintf(buf, sizeof(buf), "bufor %d%%", constrain(buforProc, 0, 100));
  d.setTextDatum(middle_right);
  d.drawString(buf, E_W - 8, y0 + H_INFO / 2);
  if (sprInfoOk) sprInfo.pushSprite(0, Y_INFO);
}

// ---------- Tytuł: wykonawca (stały) + utwór (przewijany) ----------
// "Wykonawca - Utwór" dzielimy na dwa wiersze; bez " - " cały napis idzie do drugiego wiersza.
static LGFX_Sprite sprTytul(&tft);
static String   tytulTxt;
static int      tytulSzer  = 0;
static int      tytulPoz   = 0;
static uint32_t tytulCzas  = 0;
static uint32_t tytulStop  = 0;
const  int      TYTUL_ODSTEP = 40;

inline void rysujTytulKlatka() {
  sprTytul.fillScreen(TFT_BLACK);
  sprTytul.setTextColor(kol::tekst);
  int y = H_TYTUL / 2;
  if (tytulSzer <= sprTytul.width()) {
    sprTytul.drawString(tytulTxt, 0, y);
  } else {
    sprTytul.drawString(tytulTxt, -tytulPoz, y);
    sprTytul.drawString(tytulTxt, -tytulPoz + tytulSzer + TYTUL_ODSTEP, y);
  }
  sprTytul.pushSprite(8, Y_TYTUL);
}

inline void rysujWykonawce(const String& w) {
  tft.fillRect(0, Y_ARTYSTA, E_W, H_ARTYSTA, TFT_BLACK);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(middle_left);
  tft.setClipRect(8, Y_ARTYSTA, E_W - 16, H_ARTYSTA);
  tft.drawString(w, 8, Y_ARTYSTA + H_ARTYSTA / 2);
  tft.clearClipRect();
}

inline void ustawTytul(const String& t, bool rysuj) {
  String caly = bezOgonkow(t);
  int p = caly.indexOf(" - ");
  String wyk = p > 0 ? caly.substring(0, p) : String("");
  tytulTxt  = p > 0 ? caly.substring(p + 3) : caly;
  if (rysuj) rysujWykonawce(wyk);
  tytulSzer = sprTytul.textWidth(tytulTxt);
  tytulPoz  = 0;
  tytulStop = millis() + 2000;
  if (rysuj) rysujTytulKlatka();
}

inline void animujTytul() {
  if (tytulSzer <= sprTytul.width()) return;
  uint32_t t = millis();
  if ((int32_t)(t - tytulStop) < 0 || t - tytulCzas < 30) return;
  tytulCzas = t;
  tytulPoz += 2;
  if (tytulPoz >= tytulSzer + TYTUL_ODSTEP) { tytulPoz = 0; tytulStop = t + 2000; }
  rysujTytulKlatka();
}

// ---------- Dane widma (z biblioteki audio) - rysuje je analizator na prawym ekranie ----------
static uint8_t widmo[LICZBA_PASM];
static uint8_t szczyt[LICZBA_PASM];
static bool    widmoNowe = false;

inline void ustawWidmo(const std::vector<uint32_t>& v, const std::vector<uint32_t>& p) {
  for (int i = 0; i < LICZBA_PASM; i++) {
    widmo[i]  = i < (int)v.size() ? v[i] : 0;
    szczyt[i] = i < (int)p.size() ? p[i] : 0;
  }
  widmoNowe = true;
}

// ---------- Pasek głośności / jasności ----------
// aktywny = enkoder steruje teraz tym paskiem (biała ramka)
inline void rysujPasekGlosnosci(int wartosc, int maks, bool trybJasnosci, bool aktywny = false) {
  tft.fillRect(0, Y_GLOS, E_W, H_GLOS, TFT_BLACK);
  uint16_t c = trybJasnosci ? kol::zolty : kol::jasnyZiel;
  if (trybJasnosci) ikonaSlonce(8, Y_GLOS + 1, c);
  else              ikonaGlosnik(10, Y_GLOS + 1, c);

  const int x0 = 30, w = 238;
  uint16_t ramka = aktywny ? TFT_WHITE : kol::szary;
  tft.drawRect(x0, Y_GLOS + 2, w, 11, ramka);
  if (aktywny) tft.drawRect(x0 - 1, Y_GLOS + 1, w + 2, 13, ramka);
  int wyp = (w - 4) * constrain(wartosc, 0, maks) / maks;
  tft.fillRect(x0 + 2, Y_GLOS + 4, wyp, 7, trybJasnosci ? kol::zolty : kol::zielonyVol);

  char buf[8];
  if (trybJasnosci) snprintf(buf, sizeof(buf), "%d%%", wartosc * 100 / maks);
  else              snprintf(buf, sizeof(buf), "%d", wartosc);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(middle_right);
  tft.drawString(buf, E_W - 8, Y_GLOS + H_GLOS / 2);
}

// ---------- Przyciski sterowania ----------
// 0: poprzednia  1: ciszej  2: pauza/graj  3: głośniej  4: następna  5: nagrywanie
const int LICZBA_PRZYC = 6;
const int X_PRZYC[LICZBA_PRZYC] = {6, 58, 110, 162, 214, 266};
const int W_PRZYC = 48;
bool przycNagrywa = false;        // stan przycisku nagrywania (ustawia program główny)

inline void rysujPrzycisk(int i, bool pauza) {
  int x = X_PRZYC[i];
  uint16_t ramka = (i == 2) ? kol::zolty : (i == 5) ? kol::widmoCzer : kol::niebieski;
  uint16_t ik    = (i == 2) ? kol::zolty : kol::jasnyNieb;
  tft.fillRoundRect(x, Y_PRZYC, W_PRZYC, H_PRZYC, 5, TFT_BLACK);
  tft.drawRoundRect(x, Y_PRZYC, W_PRZYC, H_PRZYC, 5, ramka);
  int cx = x + W_PRZYC / 2, cy = Y_PRZYC + H_PRZYC / 2;

  switch (i) {
    case 0:
      tft.fillRect(cx - 8, cy - 7, 3, 15, ik);
      tft.fillTriangle(cx + 7, cy - 7, cx + 7, cy + 7, cx - 4, cy, ik);
      break;
    case 1:
      ikonaGlosnik(cx - 11, cy - 7, ik);
      tft.fillRect(cx + 2, cy - 1, 9, 3, ik);
      break;
    case 2:
      if (pauza) tft.fillTriangle(cx - 5, cy - 8, cx - 5, cy + 8, cx + 8, cy, ik);
      else { tft.fillRect(cx - 6, cy - 7, 5, 15, ik); tft.fillRect(cx + 2, cy - 7, 5, 15, ik); }
      break;
    case 3:
      ikonaGlosnik(cx - 11, cy - 7, ik);
      tft.fillRect(cx + 2, cy - 1, 9, 3, ik);
      tft.fillRect(cx + 5, cy - 4, 3, 9, ik);
      break;
    case 4:
      tft.fillRect(cx + 6, cy - 7, 3, 15, ik);
      tft.fillTriangle(cx - 7, cy - 7, cx - 7, cy + 7, cx + 4, cy, ik);
      break;
    case 5:                                      // nagrywanie: czerwona kropka / kwadrat stop
      if (przycNagrywa) { tft.fillRoundRect(x + 2, Y_PRZYC + 2, W_PRZYC - 4, H_PRZYC - 4, 4, kol::ciemnyCzer); tft.fillRect(cx - 6, cy - 6, 12, 12, TFT_WHITE); }
      else tft.fillCircle(cx, cy, 8, kol::widmoCzer);
      break;
  }
}

inline int ktoryPrzycisk(int x, int y) {
  if (y < Y_PRZYC - 4 || y > Y_PRZYC + H_PRZYC + 3) return -1;
  for (int i = 0; i < LICZBA_PRZYC; i++) if (x >= X_PRZYC[i] - 2 && x < X_PRZYC[i] + W_PRZYC + 2) return i;
  return -1;
}

// ---------- Start ----------
inline void startEkranu() {
  sprTytul.setColorDepth(16);
  sprTytul.createSprite(E_W - 16, H_TYTUL);
  sprTytul.setFont(&fonts::FreeSans9pt7b);
  sprTytul.setTextDatum(middle_left);

}

// ---------- Ekran startowy "RADIO SPARROW SYSTEM" (na obu ekranach) ----------
// Parametr tft = ekran, na którym rysujemy (zasłania globalny tft).
const int Y_EQ_START = 152, H_EQ_START = 36, LICZBA_EQ_START = 21;
static uint8_t eqStart[2][LICZBA_EQ_START];   // osobno dla każdego ekranu

inline void ekranStartowy(lgfx::LovyanGFX& tft, const char* wersja) {
  tft.fillScreen(TFT_BLACK);
  tft.drawRoundRect(6, 6, E_W - 12, 228, 10, kol::niebieski);

  tft.setTextDatum(middle_center);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextColor(kol::jasnyNieb);
  tft.drawString("R  A  D  I  O", E_W / 2, 46);
  tft.drawString("S  Y  S  T  E  M", E_W / 2, 132);
  tft.drawFastHLine(30, 46, 75, kol::niebieski);
  tft.drawFastHLine(E_W - 105, 46, 75, kol::niebieski);
  tft.drawFastHLine(30, 132, 60, kol::niebieski);
  tft.drawFastHLine(E_W - 90, 132, 60, kol::niebieski);

  tft.setFont(&fonts::FreeSansBold24pt7b);
  tft.setTextColor(kol::zolty);
  tft.drawString("SPARROW", E_W / 2, 89);

  tft.setFont(&fonts::Font0);
  tft.setTextColor(kol::szary);
  tft.setTextDatum(bottom_right);
  tft.drawString(wersja, E_W - 14, 226);

  memset(eqStart, 0, sizeof(eqStart));
}

inline void klatkaStartowa(lgfx::LovyanGFX& tft) {
  const int bw = 8, odst = 4;
  const int x0 = (E_W - LICZBA_EQ_START * (bw + odst) + odst) / 2;
  for (int i = 0; i < LICZBA_EQ_START; i++) {
    int k = (&tft == (lgfx::LovyanGFX*)&::tft) ? 0 : 1;
    int cel = random(4, H_EQ_START);
    eqStart[k][i] = (eqStart[k][i] * 2 + cel) / 3;
    int h = eqStart[k][i];
    int x = x0 + i * (bw + odst);
    tft.fillRect(x, Y_EQ_START, bw, H_EQ_START - h, TFT_BLACK);
    for (int y = 0; y < h; y += 3) {
      int yy = Y_EQ_START + H_EQ_START - y - 2;
      uint16_t c = y > H_EQ_START * 75 / 100 ? kol::widmoCzer
                 : y > H_EQ_START * 45 / 100 ? kol::widmoPom : kol::widmoZiel;
      tft.fillRect(x, yy, bw, 2, c);
    }
  }
}

inline void napisStartowy(lgfx::LovyanGFX& tft, const String& txt) {
  tft.fillRect(14, 196, E_W - 80, 22, TFT_BLACK);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(middle_left);
  tft.drawString(txt, 18, 207);
}
