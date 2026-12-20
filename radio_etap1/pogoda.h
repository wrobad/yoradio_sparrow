// POGODA z Open-Meteo (https://open-meteo.com, bez klucza i konta)
// Pobierana w osobnym zadaniu co 15 minut (po błędzie ponawiana po minucie),
// rysowana w widoku POGODA prawego ekranu i w jego górnym pasku.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include "ekran.h"

// ---------- Ustawienia ----------
#define POGODA_MIASTO     "Sucha Beskidzka"
#define POGODA_SZEROKOSC  "49.74"
#define POGODA_DLUGOSC    "19.60"
const uint32_t POGODA_CO_MS    = 15UL * 60 * 1000;   // odświeżanie
const uint32_t POGODA_BLAD_MS  = 60UL * 1000;        // ponowienie po błędzie

// ---------- Dane ----------
struct Pogoda {
  bool  ok = false;
  float temp = 0, odczuwalna = 0, wiatr = 0;
  int   wilgotnosc = 0, kierunek = 0, cisnienie = 0, kod = 0;
  char  aktualizacja[6] = "--:--";
  int   dzKod[3] = {0}, dzMax[3] = {0}, dzMin[3] = {0};
  int   dzTydz[3] = {0}, dzDzien[3] = {0}, dzMies[3] = {0};
};
static Pogoda            pogoda;              // kopia dla rysowania (zadanie główne)
static Pogoda            pogodaNowa;          // wynik zadania pobierania
static SemaphoreHandle_t mutexPogoda = nullptr;
static volatile bool     pogodaGotowa = false; // nowe dane czekają na przepisanie

// ---------- Kody pogody WMO -> opis i ikona ----------
enum IkonaPogody { IP_SLONCE, IP_CHMURKA, IP_POCHMURNO, IP_MGLA, IP_DESZCZ, IP_SNIEG, IP_BURZA };

inline IkonaPogody ikonaKodu(int k) {
  if (k == 0)  return IP_SLONCE;
  if (k <= 2)  return IP_CHMURKA;
  if (k == 3)  return IP_POCHMURNO;
  if (k <= 48) return IP_MGLA;
  if ((k >= 71 && k <= 77) || k == 85 || k == 86) return IP_SNIEG;
  if (k >= 95) return IP_BURZA;
  return IP_DESZCZ;   // 51-67, 80-82
}

inline const char* opisKodu(int k) {
  switch (k) {
    case 0:  return "Bezchmurnie";
    case 1:  return "Przewaznie slonecznie";
    case 2:  return "Czesciowe zachmurzenie";
    case 3:  return "Pochmurno";
    case 45: case 48: return "Mgla";
    case 51: case 53: case 55: return "Mzawka";
    case 56: case 57: return "Marznaca mzawka";
    case 61: return "Slaby deszcz";
    case 63: return "Deszcz";
    case 65: return "Ulewa";
    case 66: case 67: return "Marznacy deszcz";
    case 71: return "Slaby snieg";
    case 73: return "Snieg";
    case 75: return "Intensywny snieg";
    case 77: return "Krupa sniezna";
    case 80: case 81: return "Przelotny deszcz";
    case 82: return "Silne przelotne opady";
    case 85: case 86: return "Przelotny snieg";
    case 95: return "Burza";
    case 96: case 99: return "Burza z gradem";
  }
  return "";
}

inline const char* kierunekWiatru(int st) {
  static const char* K[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return K[((st + 22) / 45) % 8];
}

// ---------- Proste czytanie JSON-a z Open-Meteo (bez dodatkowych bibliotek) ----------
// Szuka "klucz": po pozycji 'od' i zwraca liczbę za nim.
static bool jsonLiczba(const String& j, int od, const char* klucz, float& wynik) {
  String k = String("\"") + klucz + "\":";
  int p = j.indexOf(k, od);
  if (p < 0) return false;
  wynik = j.substring(p + k.length(), p + k.length() + 16).toFloat();
  return true;
}
// Szuka "klucz":[a,b,c,...] po pozycji 'od' i zwraca do 'ile' liczb
static int jsonTablica(const String& j, int od, const char* klucz, float* wynik, int ile) {
  String k = String("\"") + klucz + "\":[";
  int p = j.indexOf(k, od);
  if (p < 0) return 0;
  p += k.length();
  int n = 0;
  while (n < ile) {
    int q = j.indexOf(',', p), z = j.indexOf(']', p);
    if (z < 0) break;
    int kon = (q >= 0 && q < z) ? q : z;
    wynik[n++] = j.substring(p, kon).toFloat();
    if (kon == z) break;
    p = kon + 1;
  }
  return n;
}
// Szuka "klucz":["2026-12-19","2026-12-20",...] i zwraca daty
static int jsonDaty(const String& j, int od, const char* klucz, int* rok, int* mies, int* dzien, int ile) {
  String k = String("\"") + klucz + "\":[";
  int p = j.indexOf(k, od);
  if (p < 0) return 0;
  p += k.length();
  int n = 0;
  while (n < ile) {
    int q = j.indexOf('"', p);
    if (q < 0 || q > j.indexOf(']', p)) break;
    rok[n]   = j.substring(q + 1, q + 5).toInt();
    mies[n]  = j.substring(q + 6, q + 8).toInt();
    dzien[n] = j.substring(q + 9, q + 11).toInt();
    n++;
    p = j.indexOf('"', q + 1) + 1;
  }
  return n;
}

static bool pobierzPogode(Pogoda& w) {
  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + POGODA_SZEROKOSC +
               "&longitude=" + POGODA_DLUGOSC +
               "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,"
               "wind_speed_10m,wind_direction_10m,pressure_msl"
               "&daily=weather_code,temperature_2m_max,temperature_2m_min"
               "&timezone=Europe%2FWarsaw&forecast_days=4";
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(url)) return false;
  int kod = http.GET();
  if (kod != HTTP_CODE_OK) { Serial.printf("Pogoda: HTTP %d\n", kod); http.end(); return false; }
  String j = http.getString();
  http.end();

  int c = j.indexOf("\"current\":{");
  int d = j.indexOf("\"daily\":{");
  if (c < 0 || d < 0) { Serial.println("Pogoda: zla odpowiedz"); return false; }

  float v;
  if (!jsonLiczba(j, c, "temperature_2m", v)) return false;
  w.temp = v;
  if (jsonLiczba(j, c, "apparent_temperature", v)) w.odczuwalna = v;
  if (jsonLiczba(j, c, "relative_humidity_2m", v)) w.wilgotnosc = lroundf(v);
  if (jsonLiczba(j, c, "weather_code", v))         w.kod = (int)v;
  if (jsonLiczba(j, c, "wind_speed_10m", v))       w.wiatr = v;
  if (jsonLiczba(j, c, "wind_direction_10m", v))   w.kierunek = (int)v;
  if (jsonLiczba(j, c, "pressure_msl", v))         w.cisnienie = lroundf(v);
  int t = j.indexOf("\"time\":\"", c);             // "2026-12-19T21:15"
  if (t >= 0) { String g = j.substring(t + 19, t + 24); strlcpy(w.aktualizacja, g.c_str(), sizeof(w.aktualizacja)); }

  // Prognoza: dni 1..3 (jutro i dwa kolejne)
  float kody[4], mx[4], mn[4];
  int rok[4], mies[4], dz[4];
  int n1 = jsonTablica(j, d, "weather_code", kody, 4);
  int n2 = jsonTablica(j, d, "temperature_2m_max", mx, 4);
  int n3 = jsonTablica(j, d, "temperature_2m_min", mn, 4);
  int n4 = jsonDaty(j, d, "time", rok, mies, dz, 4);
  if (min(min(n1, n2), min(n3, n4)) < 4) return false;
  for (int i = 0; i < 3; i++) {
    w.dzKod[i] = (int)kody[i + 1];
    w.dzMax[i] = lroundf(mx[i + 1]);
    w.dzMin[i] = lroundf(mn[i + 1]);
    w.dzDzien[i] = dz[i + 1];
    w.dzMies[i]  = mies[i + 1];
    struct tm tm = {};
    tm.tm_year = rok[i + 1] - 1900; tm.tm_mon = mies[i + 1] - 1; tm.tm_mday = dz[i + 1]; tm.tm_hour = 12;
    mktime(&tm);
    w.dzTydz[i] = tm.tm_wday;
  }
  w.ok = true;
  return true;
}

static void zadaniePogody(void*) {
  for (;;) {
    uint32_t czekaj = POGODA_BLAD_MS;
    if (WiFi.status() == WL_CONNECTED) {
      Pogoda w;
      if (pobierzPogode(w)) {
        xSemaphoreTake(mutexPogoda, portMAX_DELAY);
        pogodaNowa = w;
        xSemaphoreGive(mutexPogoda);
        pogodaGotowa = true;
        czekaj = POGODA_CO_MS;
        Serial.printf("Pogoda: %.1f C, kod %d\n", w.temp, w.kod);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(czekaj));
  }
}

inline void startPogody() {
  mutexPogoda = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(zadaniePogody, "pogoda", 8192, nullptr, 1, nullptr, 1);
}

// Wołać w pętli: true = przyszły nowe dane (trzeba przerysować)
inline bool odbierzPogode() {
  if (!pogodaGotowa) return false;
  xSemaphoreTake(mutexPogoda, portMAX_DELAY);
  pogoda = pogodaNowa;
  xSemaphoreGive(mutexPogoda);
  pogodaGotowa = false;
  return true;
}

// ---------- Ikony pogody (s = skala, 1 = ok. 26x20 px) ----------
inline void chmuraIk(int cx, int cy, float s, uint16_t c) {
  tft2.fillCircle(cx - 5 * s, cy + 1 * s, 5 * s, c);
  tft2.fillCircle(cx + 1 * s, cy - 3 * s, 7 * s, c);
  tft2.fillCircle(cx + 8 * s, cy + 1 * s, 5 * s, c);
  tft2.fillRect(cx - 5 * s, cy + 1 * s, 13 * s + 1, 5 * s + 1, c);
}
inline void slonceIk(int cx, int cy, float r, float s) {
  tft2.fillCircle(cx, cy, r, kol::zolty);
  for (int i = 0; i < 8; i++) {
    float a = i * 45 * DEG_TO_RAD;
    tft2.drawLine(cx + (r + 3) * cosf(a), cy + (r + 3) * sinf(a),
                  cx + (r + 3 + 3 * s) * cosf(a), cy + (r + 3 + 3 * s) * sinf(a), kol::zolty);
  }
}
inline void ikonaPogody(IkonaPogody t, int cx, int cy, float s) {
  switch (t) {
    case IP_SLONCE:    slonceIk(cx, cy, 6 * s, s); break;
    case IP_CHMURKA:   slonceIk(cx + 6 * s, cy - 6 * s, 4 * s, s); chmuraIk(cx - 2 * s, cy + 2 * s, s, kol::tekst); break;
    case IP_POCHMURNO: chmuraIk(cx, cy, s, kol::tekst); break;
    case IP_MGLA:
      for (int i = 0; i < 3; i++) tft2.fillRect(cx - 10 * s, cy - 5 * s + i * 5 * s, 20 * s, max(1.0f, 2 * s), kol::szary);
      break;
    case IP_DESZCZ:
      chmuraIk(cx, cy - 2 * s, s, kol::szary);
      for (int i = 0; i < 3; i++) { int x = cx - 6 * s + i * 6 * s, y = cy + 9 * s; tft2.drawLine(x, y, x - 2 * s, y + 5 * s, kol::jasnyNieb); }
      break;
    case IP_SNIEG:
      chmuraIk(cx, cy - 2 * s, s, kol::szary);
      for (int i = 0; i < 3; i++) {
        int x = cx - 6 * s + i * 6 * s, y = cy + 9 * s;
        tft2.fillCircle(x, y, max(1.0f, 1.2f * s), TFT_WHITE);
        tft2.fillCircle(x + 3 * s, y + 4 * s, max(1.0f, 1.2f * s), TFT_WHITE);
      }
      break;
    case IP_BURZA:
      chmuraIk(cx, cy - 2 * s, s, kol::szary);
      tft2.fillTriangle(cx + 1 * s, cy + 6 * s, cx - 4 * s, cy + 14 * s, cx + 1 * s, cy + 12 * s, kol::zolty);
      tft2.fillTriangle(cx + 1 * s, cy + 10 * s, cx + 4 * s, cy + 10 * s, cx - 2 * s, cy + 19 * s, kol::zolty);
      break;
  }
}

// Liczba ze znakiem stopnia (i opcjonalnie "C"), wyrównana do prawej krawędzi xPrawy.
// Czcionki radia nie mają znaku "°", więc rysujemy go jako kółko.
inline void stopnie(int wartosc, bool zC, int xPrawy, int y, const lgfx::IFont* f, uint16_t c, int r = 2) {
  char buf[8];
  snprintf(buf, sizeof(buf), "%d", wartosc);
  tft2.setFont(f);
  tft2.setTextColor(c);
  tft2.setTextDatum(middle_right);
  int x = xPrawy;
  if (zC) { tft2.drawString("C", x, y); x -= tft2.textWidth("C") + 1; }
  int h = tft2.fontHeight();
  tft2.drawCircle(x - r - 1, y - h / 4, r, c);
  x -= 2 * r + 3;
  tft2.drawString(buf, x, y);
}

// ---------- Mała pogoda w górnym pasku prawego ekranu ----------
inline void rysujPogodeWPasku() {
  tft2.fillRect(236, 0, E_W - 236, H_PASEK, kol::pasek);
  if (!pogoda.ok) return;
  ikonaPogody(ikonaKodu(pogoda.kod), 258, 9, 0.6f);
  stopnie((int)lroundf(pogoda.temp), true, E_W - 6, H_PASEK / 2, &fonts::Font2, TFT_WHITE);
}

// ---------- Widok POGODA ----------
static const char* DNI_KROTKO[] = {"nd", "pn", "wt", "sr", "cz", "pt", "so"};

inline void rysujPogode() {
  wyczyscTresc2();
  tft2.setFont(&fonts::Font2);
  tft2.setTextDatum(middle_left);
  tft2.setTextColor(kol::morski);
  String m = bezOgonkow(POGODA_MIASTO);
  m.toUpperCase();
  tft2.drawString(m, 8, 32);
  if (!pogoda.ok) {
    tft2.setTextColor(kol::szary);
    tft2.setTextDatum(middle_center);
    tft2.drawString("Pobieram pogode...", E_W / 2, 110);
    return;
  }
  char buf[32];
  tft2.setTextColor(kol::szary);
  tft2.setTextDatum(middle_right);
  snprintf(buf, sizeof(buf), "akt. %s", pogoda.aktualizacja);
  tft2.drawString(buf, E_W - 8, 32);

  // Teraz: ikona, duża temperatura, opis
  ikonaPogody(ikonaKodu(pogoda.kod), 44, 62, 2.0f);
  tft2.setFont(&fonts::FreeSansBold24pt7b);
  tft2.setTextColor(TFT_WHITE);
  tft2.setTextDatum(middle_left);
  snprintf(buf, sizeof(buf), "%d", (int)lroundf(pogoda.temp));
  tft2.drawString(buf, 92, 70);
  int xs = 92 + tft2.textWidth(buf) + 3;
  tft2.drawCircle(xs + 4, 56, 4, TFT_WHITE);           // znak stopnia
  tft2.drawCircle(xs + 4, 56, 3, TFT_WHITE);
  tft2.setFont(&fonts::Font2);
  tft2.setTextColor(kol::tekst);
  tft2.setTextDatum(middle_left);
  tft2.drawString(opisKodu(pogoda.kod), 8, 114);

  // Szczegóły po prawej
  auto wiersz = [&](int y, const char* etykieta, const char* wartosc) {
    tft2.setTextColor(kol::szary);
    tft2.setTextDatum(middle_left);
    tft2.drawString(etykieta, 190, y);
    tft2.setTextColor(kol::tekst);
    tft2.setTextDatum(middle_right);
    tft2.drawString(wartosc, E_W - 8, y);
  };
  wiersz(54, "Odczuwalna", "");
  stopnie((int)lroundf(pogoda.odczuwalna), true, E_W - 8, 54, &fonts::Font2, kol::tekst);
  snprintf(buf, sizeof(buf), "%d km/h  %s", (int)lroundf(pogoda.wiatr), kierunekWiatru(pogoda.kierunek));
  wiersz(72, "Wiatr", buf);
  snprintf(buf, sizeof(buf), "%d%%", pogoda.wilgotnosc);
  wiersz(90, "Wilgotnosc", buf);
  snprintf(buf, sizeof(buf), "%d hPa", pogoda.cisnienie);
  wiersz(108, "Cisnienie", buf);

  tft2.drawFastHLine(0, 124, E_W, kol::linia);

  // Prognoza na 3 dni
  for (int i = 0; i < 3; i++) {
    int x = 6 + i * 104;
    tft2.drawRoundRect(x, 132, 100, 68, 6, kol::niebieski);
    snprintf(buf, sizeof(buf), "%s %d.%02d", DNI_KROTKO[pogoda.dzTydz[i]], pogoda.dzDzien[i], pogoda.dzMies[i]);
    tft2.setFont(&fonts::Font2);
    tft2.setTextColor(kol::jasnyNieb);
    tft2.setTextDatum(middle_center);
    tft2.drawString(buf, x + 50, 143);
    ikonaPogody(ikonaKodu(pogoda.dzKod[i]), x + 30, 170, 1.1f);
    stopnie(pogoda.dzMax[i], false, x + 92, 163, &fonts::FreeSansBold9pt7b, TFT_WHITE);
    stopnie(pogoda.dzMin[i], false, x + 92, 184, &fonts::Font2, kol::szary);
  }
}
