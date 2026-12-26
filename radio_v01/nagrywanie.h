// Karta SD (czytnik na lewym ekranie Waveshare, tryb SPI na szynie lewego ekranu) i nagrywanie grającej stacji.
// Ekran (LovyanGFX na SPI2 = obiekt SPI) i karta używają tej samej blokady szyny - mogą działać z różnych zadań.
//
// Nagrywanie: osobne połączenie ze stacją (drugi strumień) zapisywane bajt w bajt do pliku
// /nagrania/RRRRMMDD_GGMM_Stacja.mp3 (albo .aac / .ogg / .flac - tak, jak nadaje stacja).
// Odtwarzanie nagrań: audio.connecttoFS(SD, ...) w programie głównym.
#pragma once
#include <Arduino.h>
#include <FS.h>
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "piny.h"
#include "opcje.h"
#include "ekran.h"

#define KATALOG_NAGRAN "/nagrania"

bool kartaOk = false;

// ---------- Karta ----------
// Diagnoza karty: 0 = OK, 1 = karta nie odpowiada (przewód / karta / zworki), 2 = odpowiada, ale brak FAT32
uint8_t kartaDiag = 1;

// Ręczne CMD0 przez SPI 400 kHz: czy karta w ogóle odpowiada (0x01 = tak)
inline uint8_t kartaPing() {
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  SPI.beginTransaction(SPISettings(400000, MSBFIRST, SPI_MODE0));
  for (int i = 0; i < 10; i++) SPI.transfer(0xFF);     // 80 taktów przy CS wysoko
  digitalWrite(SD_CS, LOW);
  const uint8_t cmd0[6] = {0x40, 0, 0, 0, 0, 0x95};
  for (uint8_t b : cmd0) SPI.transfer(b);
  uint8_t r = 0xFF;
  for (int i = 0; i < 10 && r == 0xFF; i++) r = SPI.transfer(0xFF);
  digitalWrite(SD_CS, HIGH);
  SPI.transfer(0xFF);
  SPI.endTransaction();
  return r;
}

inline bool kartaStart() {
  if (SD_CS < 0) return false;
  if (kartaOk) SD.end();
  // czy przewód SD_CS dochodzi: na płytce ekranu linia ma zwykle podciągnięcie do 3,3 V
  pinMode(SD_CS, INPUT_PULLDOWN);
  delay(2);
  int poziom = digitalRead(SD_CS);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  uint8_t odp = kartaPing();
  Serial.printf("Karta SD diag: GPIO%d z pull-down = %s, CMD0 = 0x%02X (%s)\n", SD_CS,
                poziom ? "HIGH (przewod chyba jest)" : "LOW (brak podciagniecia - przewod?)",
                odp, odp == 0x01 ? "karta odpowiada" : odp == 0xFF ? "cisza" : "dziwna odpowiedz");
  // SPI (szyna lewego ekranu) jest już uruchomione przez LovyanGFX z pinami ekranu
  kartaOk = SD.begin(SD_CS, SPI, 20000000, "/sd", 5);
  if (!kartaOk) {                         // druga próba wolniej (dłuższe przewody / słabsza karta)
    SD.end();
    delay(50);
    kartaOk = SD.begin(SD_CS, SPI, 4000000, "/sd", 5);
  }
  if (kartaOk) {
    uint8_t t = SD.cardType();
    Serial.printf("Karta SD typ: %s\n", t == CARD_SDHC ? "SDHC/SDXC" : t == CARD_SD ? "SD" : t == CARD_MMC ? "MMC" : "nieznany");
  } else {
    Serial.println("Karta SD: nie odpowiada (przewod SD_CS->38? karta wlozona? format FAT32?)");
  }
  kartaDiag = kartaOk ? 0 : (odp == 0x01 ? 2 : 1);
  if (kartaOk && !SD.exists(KATALOG_NAGRAN)) SD.mkdir(KATALOG_NAGRAN);
  Serial.printf("Karta SD: %s", kartaOk ? "OK" : "brak / blad\n");
  if (kartaOk) Serial.printf(", %llu MB\n", SD.totalBytes() / (1024 * 1024));
  return kartaOk;
}

inline void rozmiarTekst(uint64_t b, char* buf, size_t n) {
  if (b >= 1000ULL * 1024 * 1024) snprintf(buf, n, "%.1f GB", b / 1073741824.0);
  else if (b >= 1024 * 1024)      snprintf(buf, n, "%.1f MB", b / 1048576.0);
  else                            snprintf(buf, n, "%u kB", (unsigned)(b / 1024));
}

inline uint64_t kartaWolne() { return kartaOk ? SD.totalBytes() - SD.usedBytes() : 0; }

// ---------- Lista nagrań ----------
const int NAGR_MAX = 60;
String   nagrNazwy[NAGR_MAX];
uint32_t nagrRozmiar[NAGR_MAX];
int      nagrIle = 0;
uint64_t nagrSuma = 0;

inline void nagraniaWczytaj() {
  nagrIle = 0; nagrSuma = 0;
  if (!kartaOk) return;
  File kat = SD.open(KATALOG_NAGRAN);
  if (!kat || !kat.isDirectory()) return;
  for (File f = kat.openNextFile(); f; f = kat.openNextFile()) {
    if (!f.isDirectory()) {
      nagrSuma += f.size();
      if (nagrIle < NAGR_MAX) { nagrNazwy[nagrIle] = f.name(); nagrRozmiar[nagrIle] = f.size(); nagrIle++; }
    }
    f.close();
  }
  kat.close();
  for (int a = 0; a < nagrIle; a++)                    // najnowsze na górze (nazwa zaczyna się od daty)
    for (int b = a + 1; b < nagrIle; b++)
      if (nagrNazwy[b] > nagrNazwy[a]) { std::swap(nagrNazwy[a], nagrNazwy[b]); std::swap(nagrRozmiar[a], nagrRozmiar[b]); }
}

inline String sciezkaNagrania(int i) {
  String n = nagrNazwy[i];
  if (n.startsWith("/")) return n.startsWith(KATALOG_NAGRAN) ? n : String(KATALOG_NAGRAN) + n;
  return String(KATALOG_NAGRAN) + "/" + n;
}

// "20261223_2150_RMF_FM.mp3" -> "23.12 21:50  RMF FM"
inline String opisNagrania(const String& nazwa) {
  String n = nazwa;
  int sl = n.lastIndexOf('/'); if (sl >= 0) n = n.substring(sl + 1);
  int kr = n.lastIndexOf('.'); if (kr > 0) n = n.substring(0, kr);
  if (n.length() > 14 && n[8] == '_' && n[13] == '_') {
    String s = n.substring(6, 8) + "." + n.substring(4, 6) + " " + n.substring(9, 11) + ":" + n.substring(11, 13) + "  " + n.substring(14);
    s.replace('_', ' ');
    return s;
  }
  n.replace('_', ' ');
  return n;
}

// ---------- Nagrywanie ----------
volatile bool nagrywa   = false;     // trwa nagrywanie
volatile bool nagrStop  = false;     // prośba o zakończenie
volatile uint32_t nagrBajty = 0;
uint32_t nagrStart = 0;
char     nagrUrl[256] = "";
char     nagrPlik[96] = "";
char     nagrBlad[48] = "";

inline int nagrSekundy() { return nagrywa ? (millis() - nagrStart) / 1000 : -1; }

static void zadanieNagrywania(void*) {
  static uint8_t buf[4096];
  bool https = strncmp(nagrUrl, "https", 5) == 0;
  WiFiClient       zwykly;
  WiFiClientSecure bezpieczny;
  if (https) bezpieczny.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("Sparrow");
  http.setTimeout(8000);
  const char* naglowki[] = {"Content-Type"};
  http.collectHeaders(naglowki, 1);
  File f;
  int kod = -1;
  if (https ? http.begin(bezpieczny, nagrUrl) : http.begin(zwykly, nagrUrl)) kod = http.GET();
  if (kod != 200) {
    snprintf(nagrBlad, sizeof(nagrBlad), "Stacja nie odpowiada (%d)", kod);
  } else {
    String typ = http.header("Content-Type");
    const char* roz = ".mp3";
    if (typ.indexOf("aac") >= 0 || typ.indexOf("mp4") >= 0) roz = ".aac";
    else if (typ.indexOf("ogg") >= 0) roz = ".ogg";
    else if (typ.indexOf("flac") >= 0) roz = ".flac";
    strlcat(nagrPlik, roz, sizeof(nagrPlik));
    f = SD.open(nagrPlik, FILE_WRITE);
    if (!f) snprintf(nagrBlad, sizeof(nagrBlad), "Nie moge zapisac na karte");
  }
  if (f) {
    Serial.printf("Nagrywanie: %s\n", nagrPlik);
    WiFiClient* s = http.getStreamPtr();
    uint32_t tFlush = millis(), tDanych = millis();
    while (!nagrStop) {
      int n = s->available();
      if (n > 0) {
        int r = s->readBytes(buf, min(n, (int)sizeof(buf)));
        if (r > 0) {
          if (f.write(buf, r) != (size_t)r) { snprintf(nagrBlad, sizeof(nagrBlad), "Blad zapisu - karta pelna?"); break; }
          nagrBajty += r; tDanych = millis();
        }
      } else {
        if (!s->connected() || millis() - tDanych > 15000) { snprintf(nagrBlad, sizeof(nagrBlad), "Stacja przerwala nadawanie"); break; }
        vTaskDelay(pdMS_TO_TICKS(10));
      }
      if (millis() - tFlush > 5000) {
        tFlush = millis();
        f.flush();
        if (kartaWolne() < 20ULL * 1024 * 1024) { snprintf(nagrBlad, sizeof(nagrBlad), "Karta pelna"); break; }
        if (opc.nagrMaxMin && millis() - nagrStart > opc.nagrMaxMin * 60000UL) break;
      }
    }
    f.close();
    Serial.printf("Nagrywanie zakonczone: %u kB\n", (unsigned)(nagrBajty / 1024));
  }
  http.end();
  if (nagrBlad[0]) Serial.printf("Nagrywanie: %s\n", nagrBlad);
  nagrywa = false;
  vTaskDelete(nullptr);
}

// Start nagrywania stacji (nazwa do pliku, adres strumienia). Zwraca false, gdy się nie da.
inline bool nagrywanieStart(const char* nazwa, const char* url) {
  if (nagrywa || !url) return false;
  nagrBlad[0] = 0;
  if (!kartaOk && !kartaStart()) { strcpy(nagrBlad, "Brak karty SD"); return false; }
  if (WiFi.status() != WL_CONNECTED) { strcpy(nagrBlad, "Brak Wi-Fi"); return false; }
  char czas[16];
  struct tm t;
  if (getLocalTime(&t, 0)) strftime(czas, sizeof(czas), "%Y%m%d_%H%M", &t);
  else snprintf(czas, sizeof(czas), "nagr_%lu", (unsigned long)(millis() / 1000));
  String s = bezOgonkow(nazwa);
  String n = "";
  for (unsigned i = 0; i < s.length() && n.length() < 24; i++) {
    char c = s[i];
    n += (isalnum((unsigned char)c) || c == '-') ? c : '_';
  }
  snprintf(nagrPlik, sizeof(nagrPlik), KATALOG_NAGRAN "/%s_%s", czas, n.c_str());
  strlcpy(nagrUrl, url, sizeof(nagrUrl));
  nagrBajty = 0; nagrStart = millis(); nagrStop = false; nagrywa = true;
  if (xTaskCreatePinnedToCore(zadanieNagrywania, "nagr", 12288, nullptr, 1, nullptr, 1) != pdPASS) {
    nagrywa = false; strcpy(nagrBlad, "Brak pamieci"); return false;
  }
  return true;
}

// Zakończenie nagrywania; czekaj = czekaj na zamknięcie pliku (np. przed wyłączeniem)
inline void nagrywanieStop(bool czekaj = false) {
  if (!nagrywa) return;
  nagrStop = true;
  if (czekaj) { uint32_t t0 = millis(); while (nagrywa && millis() - t0 < 3000) delay(20); }
}
