// Opcje z menu Ustawienia - trzymane w pamięci ESP (Preferences), zapis 2 s po ostatniej zmianie.
#pragma once
#include <Arduino.h>
#include <Preferences.h>

struct Opcje {
  uint8_t wersja      = 2;      // zmień, jeśli zmieni się układ struktury
  // Ekran
  uint8_t jasnosc     = 200;    // 0..255 (podświetlenie obu ekranów)
  uint8_t wygaszMin   = 0;      // 0 = wyłączony, inaczej minuty bez dotyku/pokrętła
  uint8_t wygaszProc  = 10;     // jasność po wygaszeniu [% jasności]
  uint8_t widokStart  = 0;      // widok prawego ekranu po starcie
  uint8_t autoWidokS  = 0;      // 0 = wył., inaczej co ile sekund następny widok
  // Dźwięk
  int8_t  glosStart   = -1;     // -1 = ostatnia, inaczej stała głośność na start
  uint8_t glosMax     = 21;     // maksymalna głośność (5..21)
  int8_t  balans      = 0;      // -16 (lewy) .. 16 (prawy) [dB tłumienia drugiego kanału]
  // Dioda
  uint8_t diodaTryb   = 0;      // 0 = stała, 1 = wskaźnik stanu, 2 = wyłączona
  uint8_t diodaKolor  = 0;      // indeks w KOLORY_DIODY
  uint8_t diodaProc   = 100;    // jasność diody [%]
  bool    diodaWygasz = true;   // gaśnie razem z wygaszaczem
  // Radio
  uint8_t stacjaStart = 0;      // 0 = ostatnia, 1 = pierwsza z listy
  bool    wylPokretlem = true;  // przytrzymanie pokrętła 3 s wyłącza radio
  // Dioda stand-by na przodzie (dodane w 0.2b - nowe pola tylko na końcu!)
  bool    ledStby     = true;   // świeci, gdy radio nie gra
  // Karta SD (0.4)
  uint8_t nagrMaxMin  = 0;      // maks. długość nagrania [min], 0 = bez limitu
};

Opcje    opc;
uint32_t opcZapisz  = 0;        // kiedy zapisać (0 = nic do zapisu)
bool     wygaszony  = false;    // wygaszacz ekranu aktywny
uint32_t tAktywnosci = 0;       // ostatni dotyk / ruch pokrętła
uint32_t tTestDiody = 0;        // test diody (tęcza) do tej chwili

inline void opcjeWczytaj() {
  Preferences p;
  p.begin("sparrow", true);
  Opcje o;
  size_t n = p.getBytesLength("opcje");             // starszy zapis (krótszy) też wczytujemy - nowe pola mają domyślne
  if (n > 0 && n <= sizeof(o) && p.getBytes("opcje", &o, n) == n && o.wersja == opc.wersja) opc = o;
  p.end();
}

inline void opcjeZmienione() { opcZapisz = millis() + 2000; }

inline void opcjeZapiszJesliTrzeba(bool teraz = false) {
  if (!opcZapisz || (!teraz && (int32_t)(millis() - opcZapisz) < 0)) return;
  opcZapisz = 0;
  Preferences p;
  p.begin("sparrow", false);
  p.putBytes("opcje", &opc, sizeof(opc));
  p.end();
  Serial.println("Opcje zapisane");
}

// ---------- Kolory diody ----------
struct KolorDiody { const char* nazwa; uint8_t r, g, b; };
const KolorDiody KOLORY_DIODY[] = {
  {"Niebieski", 0, 0, 255},   {"Bialy", 255, 255, 255}, {"Czerwony", 255, 0, 0},  {"Zielony", 0, 255, 0},
  {"Zolty", 255, 150, 0},     {"Fioletowy", 150, 0, 255}, {"Turkusowy", 0, 200, 255}, {"Rozowy", 255, 0, 110},
};
const int LICZBA_KOLOROW = sizeof(KOLORY_DIODY) / sizeof(KOLORY_DIODY[0]);

inline uint16_t kolor565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
