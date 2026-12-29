// Zakładka USTAWIENIA (lewy ekran): menu z kategoriami po lewej i pozycjami po prawej,
// plus podekrany na cały ekran: wybór sieci Wi-Fi, klawiatura hasła, łączenie, pytanie Tak/Nie.
//
// Dotyk: kategoria = przełącz; pozycja = zmień / otwórz; -/+ przy liczbach.
// Pokrętło: obrót przesuwa podświetlenie (kategorie albo pozycje), wciśnięcie wchodzi w pozycje,
//           zmienia / otwiera (przy liczbach i wyborach: tryb edycji, obrót zmienia wartość),
//           przytrzymanie = wstecz.
#pragma once
#include <WiFi.h>
#include <Preferences.h>
#include "ekran.h"
#include "stan.h"
#include "opcje.h"
#include "korektor.h"
#include "pogoda.h"
#include "nagrywanie.h"

// Z głównego programu
void zmienZakladke(int z);
void ustawUsypianie(int minuty);
int  usypianieZostalo();
void grajStacje(int n);
void ustawGlosnosc(int v);
void ustawBalans(int b);
void kalibrujEkrany();
const char* wersjaRadia();
void przelaczNagrywanie();
void grajPlik(const String& sciezka);

// ---------- Układ ----------
const int US_Y0 = 23, US_DY = 30, US_H = 27;      // wiersze pozycji
const int KAT_DY = 26, KAT_H = 24;                // wiersze kategorii (7 kategorii)
const int US_KW = 92;                             // szerokość kolumny kategorii
const int US_PX = 98, US_PY = 22, US_PW = 222, US_PH = 182;   // panel pozycji (sprite)
const int US_RX = 2, US_RW = 216;                 // wiersz pozycji w panelu

enum { K_DZWIEK, K_EKRAN, K_DIODA, K_RADIO, K_KARTA, K_SIEC, K_SYSTEM, LICZBA_KATEGORII };
const char* KATEGORIE[LICZBA_KATEGORII] = {"Dzwiek", "Ekran", "Dioda", "Radio", "Karta", "Siec", "System"};
const int POZYCJI[LICZBA_KATEGORII] = {5, 6, 6, 6, 6, 6, 6};

enum TypPozycji { P_INFO, P_WART, P_PM, P_TOG, P_IDZ, P_KOLOR };
struct Pozycja {
  const char* et = "";
  char        w[32] = "";
  uint8_t     typ = P_INFO;
  uint16_t    kol = kol::jasnyNieb;
  bool        wl = false;       // P_TOG
  uint16_t    probka = 0;       // P_KOLOR
  bool        czerwona = false;
};

enum Podekran { PE_BRAK, PE_WIFI, PE_KLAW, PE_LACZ, PE_POTW, PE_NAGR };
enum Pytanie  { POTW_RESTART, POTW_FABRYKA, POTW_ZAPOMNIJ, POTW_USUN };

// Lista nagrań (podekran)
int nagrKursor = 0, nagrGora = 0;
const int NAGR_WIERSZY = 5;
bool pytNadLista = false;         // pytanie Tak/Nie otwarte nad listą nagrań

int  ustKat = K_DZWIEK;
int  ustKursor = -1;              // -1 = podświetlona kategoria, inaczej pozycja
bool ustEdycja = false;           // pokrętło zmienia wartość pozycji
int  podekran = PE_BRAK;

static LGFX_Sprite sprUst(&tft);
static bool sprUstOk = false;

// Wi-Fi
String wifiSsid = "", wifiHaslo = "";     // sieć, z którą łączymy się teraz
bool   wifiZajete = false;                // skanowanie / łączenie z menu - pętla główna nie przeszkadza
const int WIFI_MAX = 16;
String wifiNazwy[WIFI_MAX];
int8_t wifiSila[WIFI_MAX];
bool   wifiOtwarta[WIFI_MAX];
int    wifiIle = 0, wifiKursor = 0, wifiGora = 0;
bool   wifiSkan = false;
const int WIFI_WIERSZY = 5;

// Klawiatura
String klawSsid = "", klawTekst = "";
int    klawUklad = 0, klawKursor = 11;
bool   klawPokaz = false;
const char* KLAW[3][4] = {
  {"1234567890", "qwertyuiop", "asdfghjkl@", "zxcvbnm.-_"},
  {"1234567890", "QWERTYUIOP", "ASDFGHJKL@", "ZXCVBNM.-_"},
  {"1234567890", "!#$%&*()+=", "/:;'\"?<>[]", "{}\\|^~`,_."},
};
const int KL_Y0 = 78, KL_DY = 32, KL_H = 29, KL_DOL = 206;
const int KL_DOL_X[5] = {2, 51, 100, 203, 246}, KL_DOL_W[5] = {46, 46, 100, 40, 72};

// Łączenie / pytanie
uint32_t laczStart = 0, laczKomunikat = 0;
volatile uint8_t wifiPowod = 0;            // ostatni powód rozłączenia Wi-Fi (kod ESP-IDF)

inline const char* wifiPowodTekst() {
  switch (wifiPowod) {
    case 2: case 15: case 202: case 204: case 205: case 210: return "Ruter odrzucil haslo - sprawdz je.";
    case 201:                    return "Nie widze tej sieci (2,4 GHz?).";
    case 200: case 4: case 8:    return "Ruter zerwal polaczenie - sprobuj ponownie.";
    case 0:                      return "Brak odpowiedzi rutera.";
    default: { static char b[40]; snprintf(b, sizeof(b), "Blad polaczenia (kod %u).", wifiPowod); return b; }
  }
}
int      laczWynik = 0;                   // 0 = trwa, 1 = OK, -1 = błąd
int      pytanie = POTW_RESTART, pytKursor = 0;
const char* pytTekst = "";

// =====================================================================
//                         Opis i zmiana pozycji
// =====================================================================
inline int nastepna(const int* t, int n, int v, int kier) {
  int i = 0;
  while (i < n && t[i] != v) i++;
  if (i >= n) i = 0;
  if (kier == 0) kier = 1;
  return t[((i + kier) % n + n) % n];
}

inline int procJasnosci() { return (opc.jasnosc * 100 + 127) / 255; }

inline void ustOpis(int kat, int i, Pozycja& p) {
  p = Pozycja();
  switch (kat) {
    case K_DZWIEK:
      switch (i) {
        case 0: p.et = "Korektor"; p.typ = P_IDZ;
                strlcpy(p.w, eqPreset >= 0 ? EQ_PRESETY[eqPreset].nazwa : "Wlasny", sizeof(p.w)); break;
        case 1: p.et = "Glosnosc na start"; p.typ = P_WART;
                if (opc.glosStart < 0) strcpy(p.w, "Ostatnia"); else snprintf(p.w, sizeof(p.w), "%d", opc.glosStart); break;
        case 2: p.et = "Glosnosc maks."; p.typ = P_PM; snprintf(p.w, sizeof(p.w), "%d", opc.glosMax); break;
        case 3: p.et = "Balans"; p.typ = P_PM;
                if (opc.balans == 0) strcpy(p.w, "0");
                else snprintf(p.w, sizeof(p.w), "%c %d", opc.balans < 0 ? 'L' : 'P', abs(opc.balans) / 2); break;
        case 4: p.et = "Wyjscie"; strcpy(p.w, "PCM5102"); p.kol = kol::tekst; break;
      }
      break;
    case K_EKRAN:
      switch (i) {
        case 0: p.et = "Jasnosc"; p.typ = P_PM; snprintf(p.w, sizeof(p.w), "%d %%", procJasnosci()); break;
        case 1: p.et = "Wygaszacz po"; p.typ = P_WART;
                if (opc.wygaszMin) snprintf(p.w, sizeof(p.w), "%d min", opc.wygaszMin); else strcpy(p.w, "Wyl."); break;
        case 2: p.et = "Jasnosc wygaszacza"; p.typ = P_WART; snprintf(p.w, sizeof(p.w), "%d %%", opc.wygaszProc); break;
        case 3: { static const char* W[] = {"Zegar", "Pogoda", "Analizator", "VU", "Kaseta"};
                p.et = "Widok na start"; p.typ = P_WART; strlcpy(p.w, W[opc.widokStart % 5], sizeof(p.w)); break; }
        case 4: p.et = "Auto-zmiana widoku"; p.typ = P_WART;
                if (opc.autoWidokS) snprintf(p.w, sizeof(p.w), "co %d s", opc.autoWidokS); else strcpy(p.w, "Wyl."); break;
        case 5: p.et = "Kalibracja dotyku"; p.typ = P_IDZ; break;
      }
      break;
    case K_DIODA:
      switch (i) {
        case 0: { static const char* T[] = {"Stala", "Stan radia", "Wylaczona"};
                p.et = "Tryb"; p.typ = P_WART; strlcpy(p.w, T[opc.diodaTryb % 3], sizeof(p.w)); break; }
        case 1: { const KolorDiody& k = KOLORY_DIODY[opc.diodaKolor % LICZBA_KOLOROW];
                p.et = "Kolor"; p.typ = P_KOLOR; strlcpy(p.w, k.nazwa, sizeof(p.w)); p.probka = kolor565(k.r, k.g, k.b); break; }
        case 2: p.et = "Jasnosc"; p.typ = P_PM; snprintf(p.w, sizeof(p.w), "%d %%", opc.diodaProc); break;
        case 3: p.et = "Gasnie z wygaszaczem"; p.typ = P_TOG; p.wl = opc.diodaWygasz; break;
        case 4: p.et = "Dioda stand-by (przod)"; p.typ = P_TOG; p.wl = opc.ledStby; break;
        case 5: p.et = "Test diody"; p.typ = P_IDZ; break;
      }
      break;
    case K_RADIO:
      switch (i) {
        case 0: p.et = "Wylacznik czasowy"; p.typ = P_WART;
                if (usypianieMin) { snprintf(p.w, sizeof(p.w), "Zz %d min", usypianieZostalo()); p.kol = kol::zolty; }
                else strcpy(p.w, "Wyl."); break;
        case 1: p.et = "Stacja na start"; p.typ = P_WART; strcpy(p.w, opc.stacjaStart ? "Pierwsza" : "Ostatnia"); break;
        case 2: p.et = "Pogoda dla"; strlcpy(p.w, bezOgonkow(POGODA_MIASTO).c_str(), sizeof(p.w)); p.kol = kol::tekst; break;
        case 3: p.et = "Wylacz pokretlem (3 s)"; p.typ = P_TOG; p.wl = opc.wylPokretlem; break;
        case 4: p.et = "Ulubione"; p.typ = P_IDZ; break;
        case 5: p.et = "Lista stacji"; snprintf(p.w, sizeof(p.w), "%d stacji", liczbaStacji); p.kol = kol::tekst; break;
      }
      break;
    case K_KARTA: {
      char b[16];
      switch (i) {
        case 0: p.et = "Karta SD";
                if (kartaOk) { rozmiarTekst(SD.totalBytes(), b, sizeof(b)); snprintf(p.w, sizeof(p.w), "OK  %s", b); p.kol = kol::wifiOn; }
                else { strcpy(p.w, kartaDiag == 2 ? "zly format" : "nie odpowiada"); p.kol = kol::widmoCzer; } break;
        case 1: p.et = "Wolne miejsce";
                if (kartaOk) rozmiarTekst(kartaWolne(), p.w, sizeof(p.w)); else strcpy(p.w, "-");
                p.kol = kol::tekst; break;
        case 2: p.et = "Nagrania"; p.typ = P_IDZ;
                if (kartaOk) snprintf(p.w, sizeof(p.w), "%d", nagrIle); break;
        case 3: p.et = "Nagrywaj stacje"; p.typ = P_IDZ;
                if (nagrywa) { int s = nagrSekundy(); snprintf(p.w, sizeof(p.w), "REC %d:%02d  Stop", s / 60, s % 60); p.kol = kol::widmoCzer; }
                else if (nagrBlad[0]) { strlcpy(p.w, nagrBlad, sizeof(p.w)); p.kol = kol::zolty; }
                else strcpy(p.w, "Start"); break;
        case 4: p.et = "Maks. dlugosc nagrania"; p.typ = P_WART;
                if (opc.nagrMaxMin) snprintf(p.w, sizeof(p.w), "%d min", opc.nagrMaxMin); else strcpy(p.w, "bez limitu"); break;
        case 5: p.et = "Sprawdz karte ponownie"; p.typ = P_IDZ; break;
      }
      break;
    }
    case K_SIEC: {
      bool ok = WiFi.status() == WL_CONNECTED;
      int rssi = ok ? WiFi.RSSI() : -127;
      switch (i) {
        case 0: p.et = "Wi-Fi";
                if (ok) { strlcpy(p.w, WiFi.SSID().c_str(), sizeof(p.w)); p.kol = kol::wifiOn; }
                else { strcpy(p.w, "brak polaczenia"); p.kol = kol::widmoCzer; } break;
        case 1: p.et = "Sygnal";
                if (ok) snprintf(p.w, sizeof(p.w), "%d dBm  %s", rssi,
                                 rssi > -55 ? "b.dobry" : rssi > -65 ? "dobry" : rssi > -75 ? "sredni" : "slaby");
                else strcpy(p.w, "-");
                p.kol = rssi > -65 ? kol::wifiOn : rssi > -75 ? kol::widmoPom : kol::widmoCzer; break;
        case 2: p.et = "Adres IP"; strlcpy(p.w, ok ? WiFi.localIP().toString().c_str() : "-", sizeof(p.w)); p.kol = kol::tekst; break;
        case 3: p.et = "Wybierz siec"; p.typ = P_IDZ; strcpy(p.w, "Skanuj"); break;
        case 4: p.et = "Zapomnij siec"; p.typ = P_IDZ; break;
        case 5: p.et = "Nazwa radia"; strcpy(p.w, "sparrow"); p.kol = kol::tekst; break;
      }
      break;
    }
    case K_SYSTEM:
      switch (i) {
        case 0: p.et = "Wersja"; snprintf(p.w, sizeof(p.w), "Sparrow %s", wersjaRadia()); p.kol = kol::tekst; break;
        case 1: p.et = "Wolna pamiec"; snprintf(p.w, sizeof(p.w), "%u kB PSRAM", (unsigned)(ESP.getFreePsram() / 1024)); p.kol = kol::tekst; break;
        case 2: { uint32_t m = millis() / 60000;
                p.et = "Czas pracy";
                if (m < 1440) snprintf(p.w, sizeof(p.w), "%u h %u min", (unsigned)(m / 60), (unsigned)(m % 60));
                else snprintf(p.w, sizeof(p.w), "%u dni %u h", (unsigned)(m / 1440), (unsigned)(m % 1440 / 60));
                p.kol = kol::tekst; break; }
        case 3: p.et = "Strefa czasu"; strcpy(p.w, "Polska"); p.kol = kol::tekst; break;
        case 4: p.et = "Uruchom ponownie"; p.typ = P_IDZ; break;
        case 5: p.et = "Ustawienia fabryczne"; p.typ = P_IDZ; p.czerwona = true; break;
      }
      break;
  }
}

void rysujUstawienia();
void rysujPanelUst();
void otworzWifi();
void otworzPytanie(int jakie, const char* tekst);
void otworzNagrania();

// kier: -1 / +1 = zmiana wartości, 0 = dotknięcie / wciśnięcie (przełącz, otwórz, następna wartość)
inline void ustZmien(int kat, int i, int kier) {
  bool zmiana = true;
  switch (kat) {
    case K_DZWIEK:
      switch (i) {
        case 0: zmienZakladke(Z_KOREKTOR); return;
        case 1: { static const int T[] = {-1, 5, 8, 10, 12, 15}; opc.glosStart = nastepna(T, 6, opc.glosStart, kier); break; }
        case 2: if (!kier) return;
                opc.glosMax = constrain(opc.glosMax + kier, 5, 21);
                if (glosnosc > opc.glosMax) ustawGlosnosc(opc.glosMax);
                break;
        case 3: if (!kier) return;
                opc.balans = constrain(opc.balans + kier * 2, -16, 16);
                ustawBalans(opc.balans);
                break;
        default: zmiana = false;
      }
      break;
    case K_EKRAN:
      switch (i) {
        case 0: { if (!kier) return;
                int p = constrain(procJasnosci() + kier * 10, 10, 100);
                opc.jasnosc = p * 255 / 100;
                if (!wygaszony && !uspiony) ustawJasnosc(opc.jasnosc);
                break; }
        case 1: { static const int T[] = {0, 1, 5, 15, 30, 60}; opc.wygaszMin = nastepna(T, 6, opc.wygaszMin, kier); break; }
        case 2: { static const int T[] = {0, 10, 20, 30, 50}; opc.wygaszProc = nastepna(T, 5, opc.wygaszProc, kier); break; }
        case 3: opc.widokStart = ((opc.widokStart + (kier ? kier : 1)) % 5 + 5) % 5; break;
        case 4: { static const int T[] = {0, 20, 60}; opc.autoWidokS = nastepna(T, 3, opc.autoWidokS, kier); break; }
        case 5: kalibrujEkrany(); return;
        default: zmiana = false;
      }
      break;
    case K_DIODA:
      switch (i) {
        case 0: opc.diodaTryb = ((opc.diodaTryb + (kier ? kier : 1)) % 3 + 3) % 3; break;
        case 1: opc.diodaKolor = ((opc.diodaKolor + (kier ? kier : 1)) % LICZBA_KOLOROW + LICZBA_KOLOROW) % LICZBA_KOLOROW; break;
        case 2: if (!kier) return; opc.diodaProc = constrain(opc.diodaProc + kier * 10, 10, 100); break;
        case 3: opc.diodaWygasz = !opc.diodaWygasz; break;
        case 4: opc.ledStby = !opc.ledStby; break;
        case 5: tTestDiody = millis() + 3000; zmiana = false; break;
        default: zmiana = false;
      }
      break;
    case K_RADIO:
      switch (i) {
        case 0: { static const int T[] = {0, 15, 30, 60, 90}; ustawUsypianie(nastepna(T, 5, usypianieMin, kier)); zmiana = false; break; }
        case 1: opc.stacjaStart = !opc.stacjaStart; break;
        case 3: opc.wylPokretlem = !opc.wylPokretlem; break;
        case 4: zmienZakladke(Z_ULUBIONE); return;
        default: zmiana = false;
      }
      break;
    case K_KARTA:
      switch (i) {
        case 2: otworzNagrania(); return;
        case 3: przelaczNagrywanie(); zmiana = false; break;
        case 4: { static const int T[] = {0, 30, 60, 120, 180}; opc.nagrMaxMin = nastepna(T, 5, opc.nagrMaxMin, kier); break; }
        case 5: if (!nagrywa) { kartaStart(); nagraniaWczytaj(); } zmiana = false; break;
        default: zmiana = false;
      }
      break;
    case K_SIEC:
      if (i == 3) { otworzWifi(); return; }
      if (i == 4) { otworzPytanie(POTW_ZAPOMNIJ, "Zapomniec zapisana siec?"); return; }
      zmiana = false;
      break;
    case K_SYSTEM:
      if (i == 4) { otworzPytanie(POTW_RESTART, "Uruchomic radio ponownie?"); return; }
      if (i == 5) { otworzPytanie(POTW_FABRYKA, "Przywrocic ustawienia fabryczne?"); return; }
      zmiana = false;
      break;
  }
  if (zmiana) opcjeZmienione();
  rysujPanelUst();
}

inline uint8_t typPozycji(int kat, int i) { Pozycja p; ustOpis(kat, i, p); return p.typ; }

// =====================================================================
//                               Rysowanie
// =====================================================================
inline void rysujKategorie() {
  tft.fillRect(0, US_PY, US_PX - 1, US_PH, TFT_BLACK);
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_left);
  for (int i = 0; i < LICZBA_KATEGORII; i++) {
    int y = US_Y0 + i * KAT_DY;
    if (i == ustKat) {
      tft.fillRoundRect(3, y, US_KW - 2, KAT_H, 6, kol::morski);
      if (ustKursor < 0) tft.drawRoundRect(3, y, US_KW - 2, KAT_H, 6, kol::zolty);
      tft.setTextColor(TFT_BLACK);
      tft.setFont(&fonts::FreeSansBold9pt7b);
      tft.drawString(KATEGORIE[i], 11, y + KAT_H / 2);
      tft.setFont(&fonts::Font2);
    } else {
      tft.setTextColor(kol::tekst);
      tft.drawString(KATEGORIE[i], 11, y + KAT_H / 2);
    }
  }
  tft.drawFastVLine(US_PX - 3, US_PY + 2, US_PH - 4, kol::linia);
}

inline void rysujWierszUst(lgfx::LovyanGFX& d, int i, const Pozycja& p, bool kursor, bool edycja) {
  int y = 1 + i * US_DY, x = US_RX, w = US_RW, cy = y + US_H / 2, r = x + w - 8;
  d.fillRoundRect(x, y, w, US_H, 5, kursor ? kol::pasek : (uint16_t)0x10A2);
  if (kursor) d.drawRoundRect(x, y, w, US_H, 5, kol::zolty);
  if (edycja) d.drawRoundRect(x + 1, y + 1, w - 2, US_H - 2, 4, kol::zolty);
  d.setFont(&fonts::Font2);
  d.setTextDatum(middle_left);
  d.setTextColor(p.czerwona ? kol::widmoCzer : kol::tekst);
  d.drawString(p.et, x + 8, cy);
  uint16_t kw = edycja ? kol::zolty : p.kol;
  switch (p.typ) {
    case P_INFO: case P_WART:
      d.setTextDatum(middle_right); d.setTextColor(kw); d.drawString(p.w, r, cy); break;
    case P_IDZ:
      d.setTextDatum(middle_right); d.setTextColor(kol::szary); d.drawString(">", r, cy);
      if (p.w[0]) { d.setTextColor(kw); d.drawString(p.w, r - 12, cy); }
      break;
    case P_PM:
      d.fillCircle(r - 64, cy, 9, kol::linia); d.fillRect(r - 68, cy - 1, 9, 2, TFT_WHITE);
      d.fillCircle(r - 6, cy, 9, kol::linia);  d.fillRect(r - 10, cy - 1, 9, 2, TFT_WHITE); d.fillRect(r - 7, cy - 4, 2, 9, TFT_WHITE);
      d.setTextDatum(middle_center); d.setTextColor(edycja ? kol::zolty : kol::tekst); d.drawString(p.w, r - 35, cy); break;
    case P_TOG:
      d.fillRoundRect(r - 26, cy - 7, 26, 14, 7, p.wl ? kol::morski : kol::linia);
      d.fillCircle(p.wl ? r - 7 : r - 19, cy, 5, TFT_WHITE); break;
    case P_KOLOR:
      d.fillRoundRect(r - 30, cy - 6, 30, 12, 3, p.probka);
      d.setTextDatum(middle_right); d.setTextColor(kw); d.drawString(p.w, r - 36, cy); break;
  }
}

void rysujPanelUst() {
  if (podekran != PE_BRAK || zakladka != Z_USTAWIENIA) return;
  if (!sprUstOk) {
    sprUst.setPsram(true); sprUst.setColorDepth(16);
    sprUstOk = sprUst.createSprite(US_PW, US_PH) != nullptr;
    if (!sprUstOk) return;
  }
  sprUst.fillScreen(TFT_BLACK);
  for (int i = 0; i < POZYCJI[ustKat]; i++) {
    Pozycja p;
    ustOpis(ustKat, i, p);
    rysujWierszUst(sprUst, i, p, i == ustKursor, ustEdycja && i == ustKursor);
  }
  sprUst.pushSprite(US_PX, US_PY);
}

// ---------- Nagłówek podekranu: "<" + tytuł ----------
inline void naglowekPodekranu(const char* tytul, const char* podtytul = nullptr) {
  tft.fillRect(0, Y_TRESC, E_W, 240 - Y_TRESC, TFT_BLACK);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(kol::tekst);
  tft.setTextDatum(middle_center);
  tft.drawString("<", 12, 34);
  if (podtytul) tft.setFont(&fonts::Font2); else tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(middle_left);
  tft.setTextColor(podtytul ? kol::szary : kol::tekst);
  tft.drawString(tytul, 28, 34);
  if (podtytul) {
    int x = 28 + tft.textWidth(tytul) + 6;
    tft.setFont(&fonts::FreeSansBold9pt7b);
    tft.setTextColor(kol::tekst);
    tft.setClipRect(x, 22, E_W - x - 4, 24);
    tft.drawString(podtytul, x, 34);
    tft.clearClipRect();
  }
}

inline void podpowiedz(const char* t) {
  tft.setFont(&fonts::Font0);
  tft.setTextColor(kol::szary);
  tft.setTextDatum(middle_center);
  tft.drawString(t, E_W / 2, 232);
}

// =====================================================================
//                          Wybór sieci Wi-Fi
// =====================================================================
inline void wifiKreski(int x, int y, int rssi) {
  int n = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : rssi > -85 ? 1 : 0;
  for (int i = 0; i < 4; i++) { int h = 3 + i * 3; tft.fillRect(x + i * 5, y - h, 3, h, i < n ? kol::wifiOn : kol::wifiOff); }
}

inline void rysujWierszWifi(int r) {
  int e = wifiGora + r, y = 52 + r * 31;
  tft.fillRect(0, y - 1, E_W, 30, TFT_BLACK);
  if (e >= wifiIle) return;
  bool kursor = (e == wifiKursor);
  if (kursor) { tft.fillRoundRect(4, y, 312, 28, 5, kol::pasek); tft.drawRoundRect(4, y, 312, 28, 5, kol::zolty); }
  bool pol = WiFi.status() == WL_CONNECTED && WiFi.SSID() == wifiNazwy[e];
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_left);
  tft.setTextColor(pol ? kol::wifiOn : kol::tekst);
  tft.setClipRect(10, y, 220, 28);
  tft.drawString(bezOgonkow(wifiNazwy[e]), 14, y + 14);
  tft.clearClipRect();
  if (pol) { tft.setFont(&fonts::Font0); tft.setTextDatum(middle_right); tft.drawString("polaczono", 252, y + 14); }
  if (!wifiOtwarta[e]) {                          // kłódka
    tft.fillRoundRect(257, y + 13, 10, 8, 1, kol::szary);
    tft.drawCircle(262, y + 12, 3, kol::szary);
    tft.drawCircle(262, y + 12, 2, kol::szary);
    tft.fillRect(258, y + 12, 9, 1, kol::szary);
  }
  wifiKreski(280, y + 21, wifiSila[e]);
}

inline void rysujPrzyciskSkanuj() {
  bool k = (wifiKursor < 0);
  tft.fillRoundRect(232, 23, 82, 22, 5, kol::pasek);
  if (k) tft.drawRoundRect(232, 23, 82, 22, 5, kol::zolty);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(wifiSkan ? kol::zolty : kol::jasnyNieb);
  tft.setTextDatum(middle_center);
  tft.drawString(wifiSkan ? "Szukam..." : "Skanuj", 273, 34);
  if (wifiIle > WIFI_WIERSZY) {                     // strzałki stron
    tft.fillRoundRect(176, 23, 24, 22, 5, kol::pasek); tft.fillRoundRect(204, 23, 24, 22, 5, kol::pasek);
    tft.fillTriangle(188, 28, 182, 39, 194, 39, kol::jasnyNieb);
    tft.fillTriangle(216, 39, 210, 28, 222, 28, kol::jasnyNieb);
  }
}

inline void rysujWifi() {
  naglowekPodekranu("Sieci Wi-Fi");
  rysujPrzyciskSkanuj();
  tft.drawFastHLine(0, 48, E_W, kol::linia);
  if (wifiIle == 0) {
    tft.setFont(&fonts::Font2); tft.setTextColor(kol::szary); tft.setTextDatum(middle_center);
    tft.drawString(wifiSkan ? "Szukam sieci..." : "Nie znaleziono sieci", E_W / 2, 120);
  }
  for (int r = 0; r < WIFI_WIERSZY; r++) rysujWierszWifi(r);
  podpowiedz("Pokretlo: wybor   klik: polacz   przytrzymaj: wstecz");
}

inline void wifiStartSkanu() {
  wifiSkan = true;
  wifiZajete = true;
  WiFi.scanDelete();
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect();   // trwające łączenie blokuje skanowanie
  WiFi.scanNetworks(true, false);
}

void otworzWifi() {
  podekran = PE_WIFI;
  wifiIle = 0; wifiKursor = 0; wifiGora = 0;
  wifiStartSkanu();
  rysujWifi();
}

inline void wifiOdbierzSkan() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  wifiSkan = false;
  wifiZajete = false;
  wifiIle = 0;
  for (int i = 0; i < n && wifiIle < WIFI_MAX; i++) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;                       // ukryte sieci pomijamy
    int j = 0;
    while (j < wifiIle && wifiNazwy[j] != s) j++;    // ta sama nazwa (kilka nadajników) - zostaje najsilniejszy
    if (j < wifiIle) { if (WiFi.RSSI(i) > wifiSila[j]) wifiSila[j] = WiFi.RSSI(i); continue; }
    wifiNazwy[wifiIle] = s; wifiSila[wifiIle] = WiFi.RSSI(i);
    wifiOtwarta[wifiIle] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    wifiIle++;
  }
  WiFi.scanDelete();
  for (int a = 0; a < wifiIle; a++)                   // od najsilniejszej
    for (int b = a + 1; b < wifiIle; b++)
      if (wifiSila[b] > wifiSila[a]) {
        std::swap(wifiNazwy[a], wifiNazwy[b]); std::swap(wifiSila[a], wifiSila[b]); std::swap(wifiOtwarta[a], wifiOtwarta[b]);
      }
  wifiKursor = wifiIle ? 0 : -1; wifiGora = 0;
  rysujWifi();
}

inline void wifiPrzesunKursor(int k) {
  int stary = wifiKursor;
  wifiKursor = constrain(wifiKursor + k, -1, wifiIle - 1);
  if (wifiKursor == stary) return;
  int gora = wifiGora;
  if (wifiKursor >= 0) {
    if (wifiKursor < wifiGora) wifiGora = wifiKursor;
    if (wifiKursor >= wifiGora + WIFI_WIERSZY) wifiGora = wifiKursor - WIFI_WIERSZY + 1;
  }
  if (gora != wifiGora) { for (int r = 0; r < WIFI_WIERSZY; r++) rysujWierszWifi(r); }
  else {
    if (stary >= 0) rysujWierszWifi(stary - wifiGora);
    if (wifiKursor >= 0) rysujWierszWifi(wifiKursor - wifiGora);
  }
  if (stary < 0 || wifiKursor < 0) rysujPrzyciskSkanuj();
}

void otworzKlawiature(const String& ssid);
void laczZSiecia(const String& ssid, const String& haslo);

inline void wifiWybierz(int e) {
  if (e < 0 || e >= wifiIle) return;
  if (wifiOtwarta[e]) laczZSiecia(wifiNazwy[e], "");
  else otworzKlawiature(wifiNazwy[e]);
}

// =====================================================================
//                         Klawiatura hasła
// =====================================================================
inline void klawProstokat(int idx, int& x, int& y, int& w) {
  if (idx < 40) { x = 2 + (idx % 10) * 318 / 10; y = KL_Y0 + (idx / 10) * KL_DY; w = 30; }
  else { x = KL_DOL_X[idx - 40]; y = KL_DOL; w = KL_DOL_W[idx - 40]; }
}

inline void rysujKlawisz(int idx) {
  int x, y, w;
  klawProstokat(idx, x, y, w);
  bool k = (idx == klawKursor);
  uint16_t tlo = k ? kol::pasek : (uint16_t)0x2124;
  if (idx == 44) tlo = kol::zielonyVol;
  tft.fillRoundRect(x, y, w, KL_H, 4, tlo);
  if (k) { tft.drawRoundRect(x, y, w, KL_H, 4, kol::zolty); tft.drawRoundRect(x + 1, y + 1, w - 2, KL_H - 2, 3, kol::zolty); }
  tft.setTextDatum(middle_center);
  if (idx < 40) {
    char s[2] = {KLAW[klawUklad][idx / 10][idx % 10], 0};
    tft.setFont(&fonts::FreeSansBold9pt7b);
    tft.setTextColor(k ? kol::zolty : kol::tekst);
    tft.drawString(s, x + w / 2, y + KL_H / 2);
    return;
  }
  static const char* T[5] = {"ABC", "#+=", "spacja", "<x", "Polacz"};
  const char* t = T[idx - 40];
  if (idx == 40 && klawUklad == 1) t = "abc";
  if (idx == 41 && klawUklad == 2) t = "abc";
  if (idx == 44) tft.setFont(&fonts::FreeSansBold9pt7b); else tft.setFont(&fonts::Font2);
  tft.setTextColor(idx == 44 ? TFT_BLACK : idx == 43 ? kol::widmoCzer : idx == 42 ? kol::szary : kol::jasnyNieb);
  tft.drawString(t, x + w / 2, y + KL_H / 2);
}

inline void rysujPoleHasla() {
  tft.fillRoundRect(6, 46, 270, 26, 5, 0x10A2);
  tft.drawRoundRect(6, 46, 270, 26, 5, kol::niebieski);
  String t = klawPokaz ? klawTekst : String();
  if (!klawPokaz) for (unsigned i = 0; i < klawTekst.length(); i++) t += '*';
  tft.setFont(&fonts::FreeSansBold9pt7b);
  while (t.length() && tft.textWidth(t) > 250) t.remove(0, 1);   // długie: widać koniec
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(middle_left);
  tft.drawString(t, 14, 59);
  tft.fillRect(15 + tft.textWidth(t), 51, 2, 16, kol::zolty);   // kursor tekstu
  // oko: pokaż / ukryj
  tft.fillRoundRect(282, 46, 32, 26, 5, kol::pasek);
  tft.fillCircle(298, 59, 6, klawPokaz ? kol::zolty : kol::jasnyNieb);
  tft.fillCircle(298, 59, 2, kol::pasek);
}

inline void rysujKlawiature() {
  naglowekPodekranu("Haslo:", bezOgonkow(klawSsid).c_str());
  rysujPoleHasla();
  for (int i = 0; i < 45; i++) rysujKlawisz(i);
}

void otworzKlawiature(const String& ssid) {
  podekran = PE_KLAW;
  klawSsid = ssid;
  klawTekst = (ssid == wifiSsid) ? wifiHaslo : "";
  klawUklad = 0; klawKursor = 11; klawPokaz = false;
  rysujKlawiature();
}

inline void klawNacisnij(int idx) {
  if (idx < 40) {
    if (klawTekst.length() < 63) klawTekst += KLAW[klawUklad][idx / 10][idx % 10];
    if (klawUklad == 1) { klawUklad = 0; for (int i = 10; i < 40; i++) rysujKlawisz(i); rysujKlawisz(40); }  // jedna wielka litera
    rysujPoleHasla();
    return;
  }
  switch (idx) {
    case 40: klawUklad = (klawUklad == 1) ? 0 : 1; rysujKlawiature(); break;
    case 41: klawUklad = (klawUklad == 2) ? 0 : 2; rysujKlawiature(); break;
    case 42: if (klawTekst.length() < 63) klawTekst += ' '; rysujPoleHasla(); break;
    case 43: if (klawTekst.length()) klawTekst.remove(klawTekst.length() - 1); rysujPoleHasla(); break;
    case 44: laczZSiecia(klawSsid, klawTekst); break;
  }
}

inline void klawPrzesun(int k) {
  int stary = klawKursor;
  klawKursor = ((klawKursor + k) % 45 + 45) % 45;
  rysujKlawisz(stary);
  rysujKlawisz(klawKursor);
}

inline int klawDotyk(int x, int y) {
  if (y >= KL_DOL && y < KL_DOL + KL_H + 4) {
    for (int i = 0; i < 5; i++) if (x >= KL_DOL_X[i] && x < KL_DOL_X[i] + KL_DOL_W[i]) return 40 + i;
    return -1;
  }
  if (y < KL_Y0 || y >= KL_Y0 + 4 * KL_DY) return -1;
  int r = (y - KL_Y0) / KL_DY, c = constrain((x - 2) * 10 / 318, 0, 9);
  return r * 10 + c;
}

// =====================================================================
//                    Łączenie z siecią (z podekranu)
// =====================================================================
inline void rysujLaczenie() {
  naglowekPodekranu("Laczenie:", bezOgonkow(klawSsid).c_str());
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(middle_center);
  if (laczWynik == 0)      { tft.setTextColor(kol::zolty);     tft.drawString("Lacze z siecia...", E_W / 2, 110); }
  else if (laczWynik > 0)  { tft.setTextColor(kol::wifiOn);    tft.drawString("Polaczono", E_W / 2, 110);
                             tft.setFont(&fonts::Font2); tft.setTextColor(kol::tekst);
                             tft.drawString(WiFi.localIP().toString(), E_W / 2, 140); }
  else                     { tft.setTextColor(kol::widmoCzer); tft.drawString("Nie udalo sie polaczyc", E_W / 2, 110);
                             tft.setFont(&fonts::Font2); tft.setTextColor(kol::tekst);
                             tft.drawString(wifiPowodTekst(), E_W / 2, 140); }
}

// Zatrzymuje trwające łączenie (np. ze starą siecią), żeby nowe dane zostały przyjęte.
// Bez tego ESP odrzuca nową konfigurację: "sta is connecting, cannot set config".
inline void wifiZatrzymajLaczenie() {
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, true);                     // zostaw Wi-Fi włączone, zapomnij poprzednią sieć
  for (int i = 0; i < 30 && WiFi.status() == WL_CONNECTED; i++) delay(50);
  delay(300);
}

void laczZSiecia(const String& ssid, const String& haslo) {
  podekran = PE_LACZ;
  klawSsid = ssid; klawTekst = haslo;
  laczWynik = 0; laczStart = millis(); laczKomunikat = 0;
  wifiPowod = 0;
  wifiZajete = true;
  rysujLaczenie();
  wifiZatrzymajLaczenie();
  wl_status_t st = WL_CONNECT_FAILED;
  for (int i = 0; i < 5; i++) {                     // gdyby ESP jeszcze kończył poprzednią próbę
    st = WiFi.begin(ssid.c_str(), haslo.c_str());
    if (st != WL_CONNECT_FAILED) break;
    delay(400);
  }
  Serial.printf("Wi-Fi: lacze z \"%s\" (haslo %u znakow), begin=%d\n", ssid.c_str(), (unsigned)haslo.length(), (int)st);
}

void zamknijPodekran();

inline void laczSprawdz() {
  if (laczWynik == 0) {
    if (WiFi.status() == WL_CONNECTED) {
      laczWynik = 1;
      wifiSsid = klawSsid; wifiHaslo = klawTekst;
      WiFi.setAutoReconnect(true);
      Preferences p; p.begin("wifi", false); p.putString("ssid", wifiSsid); p.putString("haslo", wifiHaslo); p.end();
      Serial.printf("Wi-Fi: polaczono z %s, zapisano\n", wifiSsid.c_str());
      rysujLaczenie();
      laczKomunikat = millis();
    } else if (millis() - laczStart > 15000) {
      laczWynik = -1;
      rysujLaczenie();
      laczKomunikat = millis();
      WiFi.disconnect();
      delay(100);
      Serial.printf("Wi-Fi: nie udalo sie, powod %u\n", wifiPowod);
      wifiZatrzymajLaczenie();
      if (wifiSsid.length()) WiFi.begin(wifiSsid.c_str(), wifiHaslo.c_str());   // wracamy do poprzedniej
    }
    return;
  }
  if (millis() - laczKomunikat < 2000) return;
  wifiZajete = false;
  if (laczWynik > 0) { ustKat = K_SIEC; ustKursor = 0; zamknijPodekran(); grajStacje(stacja); }
  else otworzKlawiature(klawSsid);
}

// =====================================================================
//                         Pytanie Tak / Nie
// =====================================================================
inline void rysujPytanie() {
  tft.fillRoundRect(20, 66, 280, 110, 10, TFT_BLACK);
  tft.drawRoundRect(20, 66, 280, 110, 10, kol::zolty);
  tft.drawRoundRect(21, 67, 278, 108, 9, kol::zolty);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(middle_center);
  tft.drawString(pytTekst, E_W / 2, 98);
  const char* T[2] = {"Anuluj", "Tak"};
  for (int i = 0; i < 2; i++) {
    int x = 44 + i * 124;
    bool k = (i == pytKursor);
    tft.fillRoundRect(x, 126, 108, 34, 6, i ? ((pytanie == POTW_FABRYKA || pytanie == POTW_USUN) ? kol::ciemnyCzer : kol::niebieski) : kol::linia);
    if (k) { tft.drawRoundRect(x, 126, 108, 34, 6, kol::zolty); tft.drawRoundRect(x + 1, 127, 106, 32, 5, kol::zolty); }
    tft.setTextColor(TFT_WHITE);
    tft.drawString(T[i], x + 54, 143);
  }
}

void otworzPytanie(int jakie, const char* tekst) {
  pytNadLista = (podekran == PE_NAGR);
  podekran = PE_POTW;
  pytanie = jakie; pytTekst = tekst; pytKursor = 0;
  rysujPytanie();
}

inline void pytanieOdpowiedz(bool tak) {
  if (tak) {
    switch (pytanie) {
      case POTW_RESTART:
        Serial.println("Restart z menu"); delay(200); ESP.restart(); break;
      case POTW_FABRYKA: {
        Preferences p; p.begin("sparrow", false); p.clear(); p.end();
        Serial.println("Ustawienia fabryczne (siec Wi-Fi zostaje) - restart"); delay(200); ESP.restart(); break; }
      case POTW_ZAPOMNIJ: {
        Preferences p; p.begin("wifi", false); p.clear(); p.end();
        Serial.println("Zapomniano zapisana siec (po restarcie: siec z sekrety.h)"); break; }
      case POTW_USUN:
        if (nagrKursor >= 0 && nagrKursor < nagrIle) {
          String s = sciezkaNagrania(nagrKursor);
          bool ok = SD.remove(s);
          Serial.printf("Usuniecie %s: %s\n", s.c_str(), ok ? "OK" : "blad");
          nagraniaWczytaj();
          if (nagrKursor >= nagrIle) nagrKursor = nagrIle - 1;
        }
        break;
    }
  }
  if (pytNadLista) { pytNadLista = false; otworzNagrania(); return; }
  zamknijPodekran();
}

// =====================================================================
//                         Lista nagrań na karcie
// =====================================================================
inline void rysujPrzyciskiNagr() {
  // [Usun] - nagłówek po prawej; kursor -1 = przycisk Usun
  bool k = (nagrKursor < 0);
  tft.fillRoundRect(232, 23, 82, 22, 5, nagrIle ? kol::ciemnyCzer : kol::linia);
  if (k) tft.drawRoundRect(232, 23, 82, 22, 5, kol::zolty);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(middle_center);
  tft.drawString("Usun", 273, 34);
  if (nagrIle > NAGR_WIERSZY) {                     // strzałki stron
    tft.fillRoundRect(176, 23, 24, 22, 5, kol::pasek); tft.fillRoundRect(204, 23, 24, 22, 5, kol::pasek);
    tft.fillTriangle(188, 28, 182, 39, 194, 39, kol::jasnyNieb);
    tft.fillTriangle(216, 39, 210, 28, 222, 28, kol::jasnyNieb);
  }
}

int nagrZaznaczone = 0;            // nagranie wskazane do usunięcia / ostatnio wybrane

inline void rysujWierszNagr(int r) {
  int e = nagrGora + r, y = 52 + r * 31;
  tft.fillRect(0, y - 1, E_W, 30, TFT_BLACK);
  if (e >= nagrIle) return;
  bool kursor = (e == nagrKursor) || (nagrKursor < 0 && e == nagrZaznaczone);
  if (kursor) { tft.fillRoundRect(4, y, 312, 28, 5, kol::pasek); tft.drawRoundRect(4, y, 312, 28, 5, nagrKursor < 0 ? kol::widmoCzer : kol::zolty); }
  tft.setFont(&fonts::Font2);
  tft.setTextDatum(middle_left);
  tft.setTextColor(kol::tekst);
  tft.setClipRect(10, y, 230, 28);
  tft.drawString(opisNagrania(nagrNazwy[e]), 14, y + 14);
  tft.clearClipRect();
  char b[16];
  rozmiarTekst(nagrRozmiar[e], b, sizeof(b));
  tft.setTextDatum(middle_right);
  tft.setTextColor(kol::szary);
  tft.drawString(b, 308, y + 14);
}

inline void rysujNagrania() {
  naglowekPodekranu("Nagrania");
  rysujPrzyciskiNagr();
  tft.drawFastHLine(0, 48, E_W, kol::linia);
  if (nagrIle == 0) {
    tft.setFont(&fonts::Font2); tft.setTextColor(kol::szary); tft.setTextDatum(middle_center);
    tft.drawString(kartaOk ? "Brak nagran" : "Brak karty SD", E_W / 2, 120);
  }
  for (int r = 0; r < NAGR_WIERSZY; r++) rysujWierszNagr(r);
  podpowiedz("Pokretlo: wybor   klik: odtworz   przytrzymaj: wstecz");
}

void otworzNagrania() {
  podekran = PE_NAGR;
  nagraniaWczytaj();
  if (nagrKursor >= nagrIle) nagrKursor = nagrIle - 1;
  if (nagrKursor < 0 && nagrIle) nagrKursor = 0;
  if (nagrKursor < nagrGora) nagrGora = max(0, nagrKursor);
  if (nagrKursor >= nagrGora + NAGR_WIERSZY) nagrGora = nagrKursor - NAGR_WIERSZY + 1;
  if (nagrGora >= nagrIle) nagrGora = 0;
  rysujNagrania();
}

inline void nagrPrzesunKursor(int k) {
  if (nagrKursor >= 0) nagrZaznaczone = nagrKursor;
  int stary = nagrKursor;
  nagrKursor = constrain(nagrKursor + k, nagrIle ? -1 : -1, nagrIle - 1);
  if (nagrKursor == stary) return;
  if (nagrKursor >= 0) {
    nagrZaznaczone = nagrKursor;
    if (nagrKursor < nagrGora) nagrGora = nagrKursor;
    if (nagrKursor >= nagrGora + NAGR_WIERSZY) nagrGora = nagrKursor - NAGR_WIERSZY + 1;
  }
  rysujPrzyciskiNagr();
  for (int r = 0; r < NAGR_WIERSZY; r++) rysujWierszNagr(r);
}

inline void nagrUsunPytaj() {
  if (!nagrIle) return;
  if (nagrKursor < 0) nagrKursor = constrain(nagrZaznaczone, 0, nagrIle - 1);
  otworzPytanie(POTW_USUN, "Usunac to nagranie?");
}

inline void nagrOdtworz(int e) {
  if (e < 0 || e >= nagrIle) return;
  nagrZaznaczone = e;
  grajPlik(sciezkaNagrania(e));
}

// =====================================================================
//                     Wejście z programu głównego
// =====================================================================
void rysujUstawienia() {
  switch (podekran) {
    case PE_WIFI: rysujWifi(); return;
    case PE_KLAW: rysujKlawiature(); return;
    case PE_LACZ: rysujLaczenie(); return;
    case PE_NAGR: rysujNagrania(); return;
    case PE_POTW: if (pytNadLista) { pytNadLista = false; otworzNagrania(); return; }
                  podekran = PE_BRAK; break;      // pytanie rysujemy na nowo nad menu
  }
  wyczyscTresc();
  rysujKategorie();
  rysujPanelUst();
}

void zamknijPodekran() {
  if (podekran == PE_WIFI && wifiSkan) { WiFi.scanDelete(); wifiSkan = false; wifiZajete = false; }
  podekran = PE_BRAK;
  if (zakladka != Z_USTAWIENIA) return;
  tft.fillRect(0, Y_TRESC, E_W, 240 - Y_TRESC, TFT_BLACK);
  rysujPasekZakladek(tft, IKONY_LEWE, zakladka);
  rysujUstawienia();
}

// Wyjście z zakładki (zmiana zakładki): zamykamy podekrany bez rysowania
inline void ustZakladkaZamknieta() {
  if (podekran == PE_WIFI && wifiSkan) { WiFi.scanDelete(); wifiSkan = false; wifiZajete = false; }
  if (podekran != PE_LACZ) podekran = PE_BRAK;
  pytNadLista = false;
  ustEdycja = false;
}

inline bool ustPelnyEkran() { return podekran == PE_WIFI || podekran == PE_KLAW || podekran == PE_LACZ || podekran == PE_NAGR || (podekran == PE_POTW && pytNadLista); }

// Dotyk w zakładce. true = obsłużony (false = np. pasek zakładek - obsłuży program główny)
inline bool ustDotyk(int x, int y) {
  switch (podekran) {
    case PE_WIFI:
      if (y < 48) {
        if (x < 40) { zamknijPodekran(); return true; }
        if (x >= 232) { if (!wifiSkan) { wifiIle = 0; wifiStartSkanu(); rysujWifi(); } return true; }
        if (wifiIle > WIFI_WIERSZY && x >= 176 && x < 202) { wifiGora = max(0, wifiGora - WIFI_WIERSZY); rysujWifi(); return true; }
        if (wifiIle > WIFI_WIERSZY && x >= 204 && x < 230) { wifiGora = min(wifiIle - 1, wifiGora + WIFI_WIERSZY); rysujWifi(); return true; }
        return true;
      }
      if (y >= 52 && y < 52 + WIFI_WIERSZY * 31) {
        int e = wifiGora + (y - 52) / 31;
        if (e < wifiIle) { wifiKursor = e; wifiWybierz(e); }
      }
      return true;
    case PE_KLAW:
      if (y < 46) { if (x < 40) { podekran = PE_WIFI; rysujWifi(); } return true; }
      if (y < 74) { if (x >= 280) { klawPokaz = !klawPokaz; rysujPoleHasla(); } return true; }
      { int k = klawDotyk(x, y);
        if (k >= 0) { int s = klawKursor; klawKursor = k; rysujKlawisz(s); rysujKlawisz(k); klawNacisnij(k); } }
      return true;
    case PE_LACZ:
      return true;
    case PE_NAGR:
      if (y < 48) {
        if (x < 40) { zamknijPodekran(); return true; }
        if (x >= 232) { nagrUsunPytaj(); return true; }
        if (nagrIle > NAGR_WIERSZY && x >= 176 && x < 202) { nagrGora = max(0, nagrGora - NAGR_WIERSZY); rysujNagrania(); return true; }
        if (nagrIle > NAGR_WIERSZY && x >= 204 && x < 230) { nagrGora = min(nagrIle - 1, nagrGora + NAGR_WIERSZY); rysujNagrania(); return true; }
        return true;
      }
      if (y >= 52 && y < 52 + NAGR_WIERSZY * 31) {
        int e = nagrGora + (y - 52) / 31;
        if (e < nagrIle) {
          int s = nagrKursor; nagrKursor = e; nagrZaznaczone = e;
          (void)s; for (int r = 0; r < NAGR_WIERSZY; r++) rysujWierszNagr(r);
          rysujPrzyciskiNagr();
          nagrOdtworz(e);
        }
      }
      return true;
    case PE_POTW:
      if (y >= 120 && y < 166) {
        if (x >= 44 && x < 152) { pytanieOdpowiedz(false); return true; }
        if (x >= 168 && x < 276) { pytanieOdpowiedz(true); return true; }
      }
      return true;
  }
  if (y >= Y_ZAKL) return false;
  if (x < US_PX - 4) {                                   // kategoria
    int r = (y - US_Y0) / KAT_DY;
    if (y >= US_Y0 && r >= 0 && r < LICZBA_KATEGORII) {
      ustKat = r; ustKursor = -1; ustEdycja = false;
      rysujKategorie(); rysujPanelUst();
    }
    return true;
  }
  int r = (y - US_Y0) / US_DY;                           // pozycja
  if (y < US_Y0 || r < 0 || r >= POZYCJI[ustKat]) return true;
  ustKursor = r; ustEdycja = false;
  if (typPozycji(ustKat, r) == P_PM) {
    int px = x - US_PX, rr = US_RX + US_RW - 8;
    if (px >= rr - 78 && px < rr - 48)  { ustZmien(ustKat, r, -1); rysujKategorie(); return true; }
    if (px >= rr - 20)                  { ustZmien(ustKat, r, +1); rysujKategorie(); return true; }
    rysujKategorie(); rysujPanelUst();
    return true;
  }
  rysujKategorie();
  ustZmien(ustKat, r, 0);
  return true;
}

// Pokrętło: obrót
inline void ustPokretlo(int k) {
  switch (podekran) {
    case PE_WIFI: wifiPrzesunKursor(k); return;
    case PE_KLAW: klawPrzesun(k); return;
    case PE_POTW: pytKursor = (k > 0) ? 1 : 0; rysujPytanie(); return;
    case PE_LACZ: return;
    case PE_NAGR: nagrPrzesunKursor(k); return;
  }
  if (ustEdycja && ustKursor >= 0) {
    int kier = k > 0 ? 1 : -1;
    for (int i = 0; i < abs(k); i++) ustZmien(ustKat, ustKursor, kier);
    return;
  }
  if (ustKursor < 0) {
    ustKat = ((ustKat + k) % LICZBA_KATEGORII + LICZBA_KATEGORII) % LICZBA_KATEGORII;
    rysujKategorie(); rysujPanelUst();
  } else {
    ustKursor = constrain(ustKursor + k, 0, POZYCJI[ustKat] - 1);
    rysujPanelUst();
  }
}

// Pokrętło: krótkie wciśnięcie
inline void ustKlik() {
  switch (podekran) {
    case PE_WIFI:
      if (wifiKursor < 0) { if (!wifiSkan) { wifiIle = 0; wifiStartSkanu(); rysujWifi(); } }
      else wifiWybierz(wifiKursor);
      return;
    case PE_KLAW: klawNacisnij(klawKursor); return;
    case PE_POTW: pytanieOdpowiedz(pytKursor == 1); return;
    case PE_LACZ: return;
    case PE_NAGR: if (nagrKursor < 0) nagrUsunPytaj(); else nagrOdtworz(nagrKursor); return;
  }
  if (ustKursor < 0) { ustKursor = 0; rysujKategorie(); rysujPanelUst(); return; }
  uint8_t t = typPozycji(ustKat, ustKursor);
  if (t == P_PM || t == P_WART || t == P_KOLOR) { ustEdycja = !ustEdycja; rysujPanelUst(); return; }
  ustZmien(ustKat, ustKursor, 0);
}

// Pokrętło: przytrzymanie = wstecz
inline void ustWstecz() {
  switch (podekran) {
    case PE_WIFI: zamknijPodekran(); return;
    case PE_KLAW: podekran = PE_WIFI; rysujWifi(); return;
    case PE_POTW: pytanieOdpowiedz(false); return;
    case PE_LACZ: return;
    case PE_NAGR: zamknijPodekran(); return;
  }
  if (ustEdycja) { ustEdycja = false; rysujPanelUst(); return; }
  if (ustKursor >= 0) { ustKursor = -1; rysujKategorie(); rysujPanelUst(); return; }
  zmienZakladke(Z_RADIO);
}

// Co obieg pętli, gdy zakładka jest otwarta
inline void ustOdswiez(bool sekunda) {
  switch (podekran) {
    case PE_WIFI: if (wifiSkan) wifiOdbierzSkan(); return;
    case PE_LACZ: laczSprawdz(); return;
    case PE_BRAK:
      if (sekunda && (ustKat == K_SIEC || ustKat == K_SYSTEM || ustKat == K_RADIO || ustKat == K_KARTA)) rysujPanelUst();
      return;
    default: return;
  }
}
