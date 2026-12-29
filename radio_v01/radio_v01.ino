// RADIO SPARROW SYSTEM - etap 0.4: nagrywanie stacji na kartę SD, lista nagrań (odtwarzanie, usuwanie)
// Ekrany IPS Waveshare 19804 (ST7789 + XPT2046 na wspólnym SPI), karta w lewym ekranie (SPI, CS = GPIO38).
// (etap 0.2 = ta sama funkcjonalność na starych ekranach ILI9341)
// ESP32-S3-N8R2 + PCM5102 (I2S) + DWA ekrany ILI9341 2.8" z dotykiem + jedno pokrętło
//
// Lewy ekran (sterowanie) - 5 zakładek: Radio, Lista, Ulubione, Korektor, Ustawienia
// Prawy ekran (wyświetlacz) - 5 widoków: Zegar, Pogoda, Analizator (Technics), VU, Kaseta
// Pogoda z Open-Meteo dla miasta ustawionego w pogoda.h (bez klucza).
// Korektor 10-pasmowy (31 Hz - 16 kHz) działający na dźwięku, zapamiętywany po restarcie.
//
// Pokrętło:
//   obrót                - głośność (w Liście: wybór stacji, w Korektorze: wartość wybranego pasma)
//   krótkie wciśnięcie   - pauza / graj (podczas wyboru stacji: włącz wybraną od razu)
//   długie wciśnięcie    - tryb wyboru stacji (obrót przełącza, wciśnięcie albo chwila bez ruchu zatwierdza)
//   podwójne wciśnięcie  - następny widok prawego ekranu
//   przytrzymanie 3 s    - wyłączenie radia (można wyłączyć w Ustawieniach)
//   W zakładce Ustawienia: obrót = wybór, wciśnięcie = wejdź / zmień, przytrzymanie = wstecz
//
// Ustawienia: kategorie Dźwięk, Ekran, Dioda, Radio, Sieć, System (ustawienia.h, opcje.h).
// Sieć Wi-Fi można wybrać z listy i wpisać hasło na ekranie (zapis w pamięci ESP).
//
// Biblioteki: LovyanGFX, ESP32-audioI2S (schreibfaul1, najnowsza z GitHuba)
// Płytka: ESP32S3 Dev Module, PSRAM: QSPI PSRAM, Flash: 8MB, Partition: 8M with spiffs
//
// Twoje pliki (nie trafiają na GitHuba): sekrety.h (opcjonalny), stacje.h, kalibracja.h, kalibracja2.h

#include <WiFi.h>
#include <time.h>
#include <Preferences.h>
#include "driver/rtc_io.h"
#include "Audio.h"
#include "piny.h"
#include "lgfx_config.h"
#include "podswietlenie.h"
#include "enkoder.h"
#include "stan.h"
#include "ekran.h"
#include "zakladki.h"
#include "korektor.h"
#include "prawy.h"
#include "opcje.h"
#include "dioda.h"
#include "ustawienia.h"

// sekrety.h jest opcjonalny: sieć można wybrać w Ustawieniach > Sieć (zapamiętana ma pierwszeństwo)
#if __has_include("sekrety.h")
  #include "sekrety.h"
  const char* SIEC_DOMYSLNA  = WIFI_SSID;
  const char* HASLO_DOMYSLNE = WIFI_PASS;
#else
  const char* SIEC_DOMYSLNA  = "";
  const char* HASLO_DOMYSLNE = "";
#endif

#if __has_include("kalibracja.h")
  #include "kalibracja.h"
#else
  #include "kalibracja_przyklad.h"
#endif
#if __has_include("kalibracja2.h")
  #include "kalibracja2.h"
#else
  #include "kalibracja2_przyklad.h"
#endif

#define WERSJA "v0.4"
const char* wersjaRadia() { return WERSJA; }
const char* STREFA_CZASU = "CET-1CEST,M3.5.0,M10.5.0/3";   // czas polski

const uint32_t OPOZNIENIE_WYBORU       = 1500;   // ms bez kręcenia -> włącz wybraną stację
const uint32_t OPOZNIENIE_WYBORU_LISTA = 3000;   // w zakładce Lista (czas na przeczytanie)
const uint32_t POWROT_TRYBU            = 5000;   // tryb wyboru stacji bez kręcenia -> wraca głośność
const uint32_t CZAS_OKIENKA            = 1500;   // jak długo widać okienko głośności

Audio      audio;
LGFX       tft;     // lewy ekran
LGFX_Prawy tft2;    // prawy ekran

// ---------- Odtwarzacz w osobnym zadaniu (rdzeń 0) ----------
enum { AUDIO_POLACZ = 1, AUDIO_GLOSNOSC, AUDIO_STOP, AUDIO_BALANS, AUDIO_PLIK, AUDIO_PAUZA_PLIKU };
char plikDoGrania[128] = "";     // ścieżka nagrania na karcie (AUDIO_PLIK)
bool graPlik = false;            // gra nagranie z karty, nie stacja
struct PolecenieAudio { uint8_t typ; int16_t arg; };
QueueHandle_t     kolejkaAudio;
SemaphoreHandle_t mutexTytul;
char              tytulBuf[256] = "";
volatile bool     nowyTytul = false;
uint32_t          tPolaczenia = 0;

void wyslijAudio(uint8_t typ, int arg) {
  PolecenieAudio p = {typ, (int16_t)arg};
  xQueueSend(kolejkaAudio, &p, 0);
}

void zadanieAudio(void*) {
  PolecenieAudio p;
  for (;;) {
    int polacz = -1;
    bool plik = false;
    while (xQueueReceive(kolejkaAudio, &p, 0) == pdTRUE) {
      switch (p.typ) {
        case AUDIO_POLACZ:   polacz = p.arg; plik = false; break;   // liczy się tylko ostatnie
        case AUDIO_PLIK:     polacz = -1; plik = true; break;
        case AUDIO_PAUZA_PLIKU: audio.pauseResume(); break;
        case AUDIO_GLOSNOSC: audio.setVolume(p.arg); break;
        case AUDIO_STOP:     polacz = -1; audio.stopSong(); break;
        case AUDIO_BALANS:   audio.setBalance(p.arg); break;
      }
    }
    if (polacz >= 0) audio.connecttohost(urlStacji(polacz));
    else if (plik) audio.connecttoFS(SD, plikDoGrania);
    audio.loop();
    vTaskDelay(1);
  }
}

// Flagi odświeżania - lewy ekran
bool odswiezStacje = true, odswiezTytul = true, odswiezGlos = true;
bool odswiezStan = true, odswiezPrzyciski = false, odswiezTresc = false, odswiezListe = false;
bool nakladkaBrudna = false;    // okienko/podgląd pokrętła do przerysowania (max co 40 ms)
bool odswiezEQ = false;
// Flagi odświeżania - prawy ekran
bool odswiezNaglowekP = true, odswiezWidok = false, odswiezGlosP = false;

// ---------- Callback biblioteki audio (wywoływany z zadania audio) ----------
void my_audio_info(Audio::msg_t m) {
  switch (m.e) {
    case Audio::evt_streamtitle:
      xSemaphoreTake(mutexTytul, portMAX_DELAY);
      strlcpy(tytulBuf, m.msg ? m.msg : "", sizeof(tytulBuf));
      xSemaphoreGive(mutexTytul);
      nowyTytul = true;
      break;
    case Audio::evt_spectrum:
      ustawWidmo(m.vec1, m.vec2);
      break;
    case Audio::evt_vu:
      if (m.vec1.size() >= 4) {
        vuL = m.vec1[0]; vuP = m.vec1[1]; vuSzczytL = m.vec1[2]; vuSzczytP = m.vec1[3];
        vuNowe = true;
      }
      break;
    case Audio::evt_bitrate:
      odswiezStan = true;
      break;
    default:
      Serial.printf("%s: %s\n", m.s ? m.s : "audio", m.msg ? m.msg : "");
      break;
  }
}

// ---------- Pomocnicze ----------
int usypianieZostalo() {
  if (!usypianieMin) return 0;
  int32_t ms = (int32_t)(usypianieMin * 60000UL) - (int32_t)(millis() - usypianieStart);
  return ms > 0 ? (ms + 59999) / 60000 : 0;
}

int buforProcent() {
  uint32_t r = audio.getInBufferSize();
  return r ? audio.inBufferFilled() * 100 / r : 0;
}

int pokazywanaStacja() { return wybieranaStacja >= 0 ? wybieranaStacja : stacja; }
bool gra() { return !pauza && audio.isRunning(); }

void rysujStan() {
  pasekRecSek = nagrSekundy();
  pasekPlik   = graPlik;
  rysujPasekStanu(pokazywanaStacja(), liczbaStacji, audio.getCodecname(), audio.getBitRate(),
                  pauza, usypianieZostalo(), wyciszony);
}

// =====================================================================
//                       LEWY EKRAN - zakładki
// =====================================================================
void rysujZakladke() {
  switch (zakladka) {
    case Z_RADIO:
      wyczyscTresc();
      rysujGrupe(grupaNazwa(stacja));
      rysujNazweStacji(nazwaStacji(stacja));
      ustawTytul(tytul, true);
      rysujInfoStrumienia(audio.getCodecname(), audio.getBitRate(), audio.getSampleRate(), buforProcent());
      rysujPasekGlosnosci(glosnosc, 21, false, false);
      for (int i = 0; i < LICZBA_PRZYC; i++) rysujPrzycisk(i, pauza);
      break;
    case Z_LISTA:
      listaPokazStacje(pokazywanaStacja());
      rysujListe(stacja, wybieranaStacja);
      break;
    case Z_ULUBIONE:
      rysujUlubione(stacja);
      break;
    case Z_KOREKTOR:
      rysujKorektor();
      break;
    case Z_USTAWIENIA:
      rysujUstawienia();
      break;
  }
}

// Okienko / podgląd pokrętła na lewym ekranie (zależnie od zakładki)
void pokazNakladke() {
  if (zakladka == Z_RADIO) {                      // zakładka Radio ma własne elementy
    if (wybieranaStacja >= 0) {
      rysujGrupe(grupaNazwa(wybieranaStacja));
      rysujNazweStacji(nazwaStacji(wybieranaStacja), TFT_WHITE);
    }
    odswiezGlos = true;
    return;
  }
  if (wybieranaStacja >= 0) {
    if (zakladka == Z_LISTA) { listaPokazStacje(wybieranaStacja); odswiezListeOszczednie(stacja, wybieranaStacja); }
    else { toastStacja(wybieranaStacja, liczbaStacji, nazwaStacji(wybieranaStacja)); toastWidoczny = true; }
  } else if (toastKoniec) {
    toastPasek(glosnosc, 21, false);
    toastWidoczny = true;
  }
}

void schowajNakladke() {
  toastKoniec = 0;
  if (toastWidoczny) { toastWidoczny = false; rysujZakladke(); }
}

void zmienZakladke(int z) {
  int nowa = (z % LICZBA_ZAKLADEK + LICZBA_ZAKLADEK) % LICZBA_ZAKLADEK;
  if (zakladka == Z_USTAWIENIA && nowa != Z_USTAWIENIA) ustZakladkaZamknieta();
  zakladka = nowa;
  toastWidoczny = false;
  toastKoniec = 0;
  eqEdycja = false;
  if (!(zakladka == Z_USTAWIENIA && ustPelnyEkran())) rysujPasekZakladek(tft, IKONY_LEWE, zakladka);
  rysujZakladke();
  if (wybieranaStacja >= 0) pokazNakladke();
}

// =====================================================================
//                       PRAWY EKRAN - widoki
// =====================================================================
void rysujWidokPrawy() {
  switch (widok) {
    case W_ZEGAR:      rysujZegar(true, nazwaStacji(stacja), glosnosc); break;
    case W_POGODA:     rysujPogode(); break;
    case W_KASETA:     rysujKasete(nazwaStacji(stacja), tytul); break;
    case W_ANALIZATOR: rysujAnalizator(); break;
    case W_VU:         rysujVU(nazwaStacji(stacja), tytul); break;
  }
}

void zmienWidok(int w) {
  widok = (w % LICZBA_WIDOKOW + LICZBA_WIDOKOW) % LICZBA_WIDOKOW;
  rysujPasekZakladek(tft2, IKONY_PRAWE, widok);
  rysujWidokPrawy();
}

// ---------- Sterowanie ----------
void grajStacje(int n) {
  if (liczbaStacji == 0) return;
  stacja = (n % liczbaStacji + liczbaStacji) % liczbaStacji;
  pauza  = false;
  graPlik = false;
  tytul  = "";
  odswiezStacje = odswiezTytul = odswiezStan = odswiezPrzyciski = odswiezTresc = true;
  odswiezNaglowekP = odswiezWidok = true;
  Serial.printf("Stacja %d: %s\n", stacja + 1, urlStacji(stacja));
  tPolaczenia = millis();
  kasetaOdPoczatku();
  wyslijAudio(AUDIO_POLACZ, stacja);
}

// Odtwarzanie nagrania z karty (lista w Ustawienia > Karta > Nagrania)
void grajPlik(const String& sciezka) {
  if (!kartaOk) return;
  strlcpy(plikDoGrania, sciezka.c_str(), sizeof(plikDoGrania));
  graPlik = true;
  pauza   = false;
  tytul   = "Nagranie: " + opisNagrania(sciezka);
  odswiezTytul = odswiezStan = odswiezPrzyciski = odswiezWidok = true;
  Serial.printf("Odtwarzam z karty: %s\n", plikDoGrania);
  tPolaczenia = millis();
  kasetaOdPoczatku();
  wyslijAudio(AUDIO_PLIK, 0);
}

// Przycisk nagrywania: start / stop nagrywania grającej stacji
void przelaczNagrywanie() {
  if (nagrywa) { nagrywanieStop(); odswiezStan = true; return; }
  if (!nagrywanieStart(nazwaStacji(stacja), urlStacji(stacja))) {
    tytul = String("Nagrywanie: ") + nagrBlad;     // komunikat w miejscu tytułu
    odswiezTytul = true;
  }
  odswiezStan = true;
}

void ustawGlosnosc(int v) {
  glosnosc  = constrain(v, 0, (int)opc.glosMax);
  wyciszony = false;
  wyslijAudio(AUDIO_GLOSNOSC, glosnosc);
  odswiezGlos = odswiezStan = odswiezGlosP = true;
}

// Balans: -16 (tylko lewy) .. 0 .. 16 (tylko prawy) [dB]
void ustawBalans(int b) {
  wyslijAudio(AUDIO_BALANS, constrain(b, -16, 16));
}

void przelaczWyciszenie() {
  wyciszony = !wyciszony;
  wyslijAudio(AUDIO_GLOSNOSC, wyciszony ? 0 : glosnosc);
  odswiezStan = true;
}

void przelaczPauze() {
  if (graPlik) {                                   // nagranie z karty: zwykła pauza / wznowienie
    wyslijAudio(AUDIO_PAUZA_PLIKU, 0);
    pauza = !pauza;
    tPolaczenia = millis();
    odswiezPrzyciski = odswiezStan = true;
    return;
  }
  if (pauza) { grajStacje(stacja); return; }       // radio na żywo: wznowienie = ponowne połączenie
  wyslijAudio(AUDIO_STOP, 0);
  pauza = true;
  odswiezPrzyciski = odswiezStan = true;
}

void ustawUsypianie(int minuty) {
  usypianieMin   = minuty;
  usypianieStart = millis();
  odswiezStan = true;
}

void sprawdzUsypianie() {
  if (!usypianieMin || millis() - usypianieStart < usypianieMin * 60000UL) return;
  usypianieMin = 0;
  wyslijAudio(AUDIO_STOP, 0);
  pauza = true;
  jasnoscPrzedSnem = opc.jasnosc;
  ustawJasnosc(0);
  uspiony = true;
  odswiezStan = odswiezPrzyciski = true;
  if (zakladka == Z_USTAWIENIA && podekran == PE_BRAK) rysujPanelUst();
  Serial.println("Wylacznik czasowy: dobranoc");
}

// ---------- Wyłączanie (przytrzymanie pokrętła 3 s) ----------
// Zapisuje stację i głośność, gasi ekrany i diodę, usypia ESP w głębokim śnie.
// Wciśnięcie pokrętła budzi radio: start od nowa z zapisaną stacją i głośnością.
void wylaczRadio() {
  Serial.println("Wylaczanie...");
  nagrywanieStop(true);                              // zamknij plik nagrania
  Preferences p;
  p.begin("sparrow", false);
  p.putInt("stacja", stacja);
  p.putInt("glosnosc", glosnosc);
  p.end();
  eqZapiszJesliTrzeba();
  wyslijAudio(AUDIO_STOP, 0);

  for (auto* d : {(lgfx::LovyanGFX*)&tft, (lgfx::LovyanGFX*)&tft2}) {
    d->fillScreen(TFT_BLACK);
    d->setFont(&fonts::FreeSansBold12pt7b);
    d->setTextColor(kol::tekst);
    d->setTextDatum(middle_center);
    d->drawString("Do widzenia", E_W / 2, 120);
  }
  delay(1200);
  while (digitalRead(ENC_SW) == LOW) delay(10);      // czekamy na puszczenie pokrętła
  delay(100);

  opcjeZapiszJesliTrzeba(true);
  if (PIN_RGB >= 0) rgbLedWrite(PIN_RGB, 0, 0, 0);   // WS2812 pamięta kolor - gasimy ją jawnie
  if (PIN_LED_STBY >= 0) {                           // dioda stand-by świeci przez cały głęboki sen
    ledStbyUstaw(opc.ledStby);
    gpio_hold_en((gpio_num_t)PIN_LED_STBY);
  }
  tft.sleep();
  tft2.sleep();
  for (int pin : {PIN_TFT_BL, P2_BL}) {              // podświetlenie: stan niski utrzymany w czasie snu
    ledcDetach(pin);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
    gpio_hold_en((gpio_num_t)pin);
  }
  gpio_deep_sleep_hold_en();                         // (jeśli kompilator go nie zna - usuń tę linię, gpio_hold_en wystarczy)

  rtc_gpio_pullup_en((gpio_num_t)ENC_SW);
  rtc_gpio_pulldown_dis((gpio_num_t)ENC_SW);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)ENC_SW, 0);
  Serial.println("Dobranoc - obudzi wcisniecie pokretla");
  Serial.flush();
  esp_deep_sleep_start();
}

void obudz() {
  uspiony = false;
  wygaszony = false;
  tAktywnosci = millis();
  ustawJasnosc(opc.jasnosc);
}

// Wygaszacz: po opc.wygaszMin minut bez dotyku i pokrętła ekrany przygasają do opc.wygaszProc %
// Zwraca true, jeśli to zdarzenie tylko wybudziło ekrany (wtedy nic więcej nie robi).
bool aktywnosc() {
  tAktywnosci = millis();
  if (uspiony) { obudz(); return true; }
  if (wygaszony) { wygaszony = false; ustawJasnosc(opc.jasnosc); return true; }
  return false;
}

void sprawdzWygaszacz() {
  if (wygaszony || uspiony || !opc.wygaszMin) return;
  if (millis() - tAktywnosci < opc.wygaszMin * 60000UL) return;
  wygaszony = true;
  ustawJasnosc(opc.jasnosc * opc.wygaszProc / 100);
}

// Auto-zmiana widoku prawego ekranu co opc.autoWidokS sekund
void sprawdzAutoWidok() {
  static uint32_t t0 = 0;
  if (!opc.autoWidokS || uspiony) { t0 = millis(); return; }
  if (millis() - t0 < opc.autoWidokS * 1000UL) return;
  t0 = millis();
  zmienWidok(widok + 1);
}

// Podgląd stacji (zatwierdzany po chwili) - z pokrętła albo dotyku skali
void wybierzStacje(int n) {
  if (liczbaStacji == 0) return;
  wybieranaStacja = (n % liczbaStacji + liczbaStacji) % liczbaStacji;
  tWyboru = millis();
  nakladkaBrudna = true;
  odswiezStan = odswiezNaglowekP = true;
}

void zakonczWybor() {
  int s = wybieranaStacja;
  wybieranaStacja = -1;
  trybEnk = TRYB_GLOSNOSC;
  if (s >= 0 && s != stacja) grajStacje(s);
  else { odswiezStacje = odswiezStan = odswiezTresc = odswiezNaglowekP = true; }
  schowajNakladke();
  if (zakladka == Z_LISTA)  odswiezListe = true;      // zdejmij białą ramkę wyboru
  if (zakladka == Z_RADIO)  rysujGrupe(grupaNazwa(stacja));
}

// Chwilowe okienko głośności
void pokazGlosnoscChwilowo() {
  if (zakladka == Z_RADIO) { odswiezGlos = true; return; }
  if (wybieranaStacja >= 0) return;
  toastKoniec = millis() + CZAS_OKIENKA;
  nakladkaBrudna = true;
}

// =====================================================================
//                               DOTYK
// =====================================================================
// Lewy ekran
void klikniecieLewy(int x, int y) {
  if (zakladka == Z_USTAWIENIA && ustDotyk(x, y)) return;
  int z = ktoraZakladka(x, y);
  if (z >= 0) { zmienZakladke(z); return; }

  switch (zakladka) {
    case Z_RADIO:
      if (y >= Y_STACJA && y < Y_STACJA + H_STACJA) { zmienZakladke(Z_LISTA); return; }  // nazwa -> lista
      switch (ktoryPrzycisk(x, y)) {
        case 0: grajStacje(stacja - 1);      break;
        case 1: ustawGlosnosc(glosnosc - 1); break;
        case 2: przelaczPauze();             break;
        case 3: ustawGlosnosc(glosnosc + 1); break;
        case 4: grajStacje(stacja + 1);      break;
        case 5: przelaczNagrywanie();        break;
        default: break;
      }
      break;
    case Z_LISTA: {
      int n = listaDotyk(y);
      if (n >= 0) { wybieranaStacja = -1; trybEnk = TRYB_GLOSNOSC; grajStacje(n); }
      break;
    }
    case Z_ULUBIONE: {
      int n = ulubioneDotyk(x, y);
      if (n >= 0) grajStacje(n);
      break;
    }
    case Z_KOREKTOR: {
      int a, b;
      int r = korektorDotyk(x, y, a, b);
      if (r == 1) { eqPasmo = a; eqUstawPasmo(a, b); odswiezEQ = true; }
      if (r == 2) { eqUstawPreset(a); odswiezEQ = true; }
      break;
    }
    default: break;
  }
}

void obsluzDotykLewy() {
  static bool     wcisniety = false, przeciaganie = false, pominKlik = false;
  static int      x0, y0, yOst;
  static uint32_t tOstatni = 0;

  int32_t x, y;
  if (tft.getTouch(&x, &y)) {
    tOstatni = millis();
    if (!wcisniety) {                        // początek dotyku
      wcisniety = true; przeciaganie = false; pominKlik = false;
      x0 = x; y0 = y; yOst = y;
      if (aktywnosc()) pominKlik = true;
      return;
    }
    if (pominKlik) return;
    // Przeciąganie listy
    if (zakladka == Z_LISTA && y0 >= Y_LISTY && y0 < Y_ZAKL - 4) {
      if (!przeciaganie && abs(y - y0) > 12) przeciaganie = true;
      if (przeciaganie) {
        int kroki = (yOst - y) / H_WIERSZA;
        if (kroki) { listaPrzewin(kroki); yOst -= kroki * H_WIERSZA; odswiezListe = true; }
      }
    }
    // Przesuwanie suwaków korektora
    if (zakladka == Z_KOREKTOR) {
      int a, b;
      if (korektorDotyk(x, y, a, b) == 1 && (a != eqPasmo || b != eqZysk[a])) {
        przeciaganie = true;
        eqPasmo = a; eqUstawPasmo(a, b); odswiezEQ = true;
      }
    }
    return;
  }
  // Puszczenie (z tolerancją na chwilowe zaniki odczytu)
  if (wcisniety && millis() - tOstatni > 60) {
    wcisniety = false;
    if (!przeciaganie && !pominKlik) klikniecieLewy(x0, y0);
  }
}

// Prawy ekran
void klikniecieprawy(int x, int y) {
  int w = ktoryWidok(x, y);
  if (w >= 0) { zmienWidok(w); return; }
  if (y > H_PASEK) zmienWidok(widok + 1);                       // dotknięcie widoku = następny widok
}

void obsluzDotykPrawy() {
  static bool     wcisniety = false, pominKlik = false;
  static int      x0, y0;
  static uint32_t tOstatni = 0;

  int32_t x, y;
  if (tft2.getTouch(&x, &y)) {
    tOstatni = millis();
    if (!wcisniety) {
      wcisniety = true; pominKlik = false;
      x0 = x; y0 = y;
      if (aktywnosc()) pominKlik = true;
    }
    return;
  }
  if (wcisniety && millis() - tOstatni > 60) {
    wcisniety = false;
    if (!pominKlik) klikniecieprawy(x0, y0);
  }
}

void obsluzDotyk() {
  static uint32_t tCzytania = 0;
  if (millis() - tCzytania < 15) return;        // odczyt dotyku co 15 ms
  tCzytania = millis();
  obsluzDotykLewy();
  obsluzDotykPrawy();
}

// =====================================================================
//                              POKRĘTŁO
// =====================================================================
void obsluzPokretlo() {
  int k = enk.kroki();
  ZdarzeniePrzycisku p = enk.przycisk();
  if (k || p != PRZ_BRAK) { if (aktywnosc()) return; }

  // Zakładka Ustawienia ma własną obsługę pokrętła (poza wyborem stacji)
  if (zakladka == Z_USTAWIENIA && trybEnk != TRYB_STACJE && wybieranaStacja < 0) {
    if (k) { tEnkoder = millis(); ustPokretlo(k); }
    switch (p) {
      case PRZ_KROTKO:   ustKlik(); break;
      case PRZ_DLUGO:    ustWstecz(); break;
      case PRZ_PODWOJNE: zmienWidok(widok + 1); break;
      case PRZ_WYLACZ:   if (opc.wylPokretlem) wylaczRadio(); break;
      default: break;
    }
    return;
  }

  if (k) {
    tEnkoder = millis();
    if (trybEnk == TRYB_STACJE || zakladka == Z_LISTA) {
      wybierzStacje(pokazywanaStacja() + k);
    } else if (zakladka == Z_KOREKTOR) {
      eqUstawPasmo(eqPasmo, eqZysk[eqPasmo] + k);
      odswiezEQ = true;
    } else {
      ustawGlosnosc(glosnosc + k);
      pokazGlosnoscChwilowo();
    }
  }

  // Zatwierdzenie wybranej stacji po chwili bez kręcenia
  uint32_t opoznienie = (zakladka == Z_LISTA) ? OPOZNIENIE_WYBORU_LISTA : OPOZNIENIE_WYBORU;
  if (wybieranaStacja >= 0 && millis() - tWyboru > opoznienie) zakonczWybor();

  switch (p) {
    case PRZ_KROTKO:
      if (wybieranaStacja >= 0) zakonczWybor();            // włącz wybraną od razu
      else                      przelaczPauze();
      break;
    case PRZ_DLUGO:
      if (trybEnk == TRYB_STACJE) { zakonczWybor(); break; }
      trybEnk  = TRYB_STACJE;
      tEnkoder = millis();
      wybierzStacje(stacja);                               // zaczynamy od grającej
      break;
    case PRZ_PODWOJNE:
      zmienWidok(widok + 1);
      break;
    case PRZ_WYLACZ:
      if (opc.wylPokretlem) wylaczRadio();
      break;
    default: break;
  }

  // Tryb wyboru bez kręcenia -> powrót do głośności
  if (trybEnk == TRYB_STACJE && wybieranaStacja < 0 && millis() - tEnkoder > POWROT_TRYBU) trybEnk = TRYB_GLOSNOSC;
}

// ---------- Serial Monitor ----------
// + / - głośność, n / p stacja, [ / ] jasność, spacja pauza, t / T zakładka, w / W widok, m wyciszenie
void obsluzSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '[') { opc.jasnosc = constrain(opc.jasnosc - 25, 25, 255); ustawJasnosc(opc.jasnosc); opcjeZmienione(); Serial.printf("Jasnosc: %d\n", blJasnosc); }
  if (c == ']') { opc.jasnosc = constrain(opc.jasnosc + 25, 25, 255); ustawJasnosc(opc.jasnosc); opcjeZmienione(); Serial.printf("Jasnosc: %d\n", blJasnosc); }
  if (c == '+') ustawGlosnosc(glosnosc + 1);
  if (c == '-') ustawGlosnosc(glosnosc - 1);
  if (c == 'n') grajStacje(stacja + 1);
  if (c == 'p') grajStacje(stacja - 1);
  if (c == ' ') przelaczPauze();
  if (c == 't') zmienZakladke(zakladka + 1);
  if (c == 'T') zmienZakladke(zakladka - 1);
  if (c == 'w') zmienWidok(widok + 1);
  if (c == 'W') zmienWidok(widok - 1);
  if (c == 'm') przelaczWyciszenie();
}

// ---------- Dioda RGB: wskaźnik stanu ----------
void aktualizujDiode() {
  static uint32_t t0 = 0;
  if (millis() - t0 < 100) return;
  t0 = millis();
  bool testDiody = tTestDiody && (int32_t)(tTestDiody - millis()) > 0;
  ledStbyUstaw(testDiody ? (millis() / 400) % 2 : (opc.ledStby && (uspiony || !gra())));
  if (uspiony)                              diodaPokaz(D_USPIONE);
  else if (WiFi.status() != WL_CONNECTED)   diodaPokaz(D_BRAK_WIFI);
  else if (pauza)                           diodaPokaz(D_PAUZA);
  else if (wyciszony)                       diodaPokaz(D_WYCISZONE);
  else if (!audio.isRunning())              diodaPokaz(millis() - tPolaczenia < 15000 ? D_LACZENIE : D_BLAD_STACJI);
  else if (buforProcent() < 15)             diodaPokaz(D_SLABY_BUFOR);
  else                                      diodaPokaz(D_GRA);
}

// =====================================================================
//                         ODŚWIEŻANIE EKRANÓW
// =====================================================================
void odswiezLewy(bool sekunda) {
  static uint32_t tStan = 0, tNakl = 0;

  bool pelny = (zakladka == Z_USTAWIENIA && ustPelnyEkran());     // podekran Wi-Fi zasłania pasek stanu
  if (((odswiezStan && millis() - tStan > 150) || sekunda) && !pelny) { odswiezStan = false; tStan = millis(); rysujStan(); }

  if (toastKoniec && (int32_t)(millis() - toastKoniec) > 0 && wybieranaStacja < 0) schowajNakladke();
  if (nakladkaBrudna && millis() - tNakl > 40) { nakladkaBrudna = false; tNakl = millis(); pokazNakladke(); }

  if (!toastWidoczny) {
    switch (zakladka) {
      case Z_RADIO:
        if (odswiezStacje && wybieranaStacja < 0) { rysujGrupe(grupaNazwa(stacja)); rysujNazweStacji(nazwaStacji(stacja)); }
        if (odswiezTytul) ustawTytul(tytul, true);
        if (odswiezGlos)  rysujPasekGlosnosci(glosnosc, 21, false, false);
        if (odswiezPrzyciski) rysujPrzycisk(2, pauza);
        if (przycNagrywa != nagrywa) { przycNagrywa = nagrywa; rysujPrzycisk(5, pauza); odswiezStan = true; }
        if (sekunda) rysujInfoStrumienia(audio.getCodecname(), audio.getBitRate(), audio.getSampleRate(), buforProcent());
        animujTytul();
        break;
      case Z_LISTA:
        if (odswiezTresc) listaPokazStacje(stacja);
        if (odswiezTresc || odswiezListe) odswiezListeOszczednie(stacja, wybieranaStacja);
        break;
      case Z_ULUBIONE:
        if (odswiezTresc) rysujUlubione(stacja);
        break;
      case Z_KOREKTOR:
        if (odswiezEQ) { rysujNaglowekEQ(); rysujSuwakiEQ(); rysujPresetyEQ(); }
        break;
      case Z_USTAWIENIA:
        ustOdswiez(sekunda);
        break;
    }
    odswiezStacje = odswiezGlos = odswiezPrzyciski = odswiezTresc = odswiezListe = odswiezEQ = false;
  }
}

void odswiezPrawy() {
  static uint32_t tZegar = 0;
  static int ostatniaPokazywana = -2;

  bool nowaPogoda = odbierzPogode();
  if (nowaPogoda) odswiezNaglowekP = true;
  if (pokazywanaStacja() != ostatniaPokazywana) { ostatniaPokazywana = pokazywanaStacja(); odswiezNaglowekP = true; }
  if (odswiezNaglowekP) {
    odswiezNaglowekP = false;
    rysujNaglowekPrawy(nazwaStacji(pokazywanaStacja()), wybieranaStacja >= 0);
  }

  switch (widok) {
    case W_ZEGAR:
      if (odswiezWidok || odswiezGlosP) rysujStopkeZegara(nazwaStacji(stacja), glosnosc);
      if (millis() - tZegar > 200) { tZegar = millis(); rysujZegar(false, nazwaStacji(stacja), glosnosc); }
      break;
    case W_POGODA:
      if (nowaPogoda) rysujPogode();
      break;
    case W_KASETA:
      if (odswiezWidok || odswiezTytul) rysujNaklejke(nazwaStacji(stacja), tytul);
      animujKasete(gra() && !wyciszony);
      break;
    case W_ANALIZATOR:
      break;                                       // klatkaAnalizatora() niżej
    case W_VU:
      if (odswiezWidok || odswiezTytul) rysujStopkeVU(nazwaStacji(stacja), tytul);
      rysujIgly();
      break;
  }
  odswiezWidok = odswiezGlosP = false;
  klatkaAnalizatora(!gra() || wyciszony || uspiony, widok == W_ANALIZATOR);
}

void odswiezEkrany() {
  static uint32_t tSek = 0;
  bool sekunda = millis() - tSek > 1000;
  if (sekunda) tSek = millis();

  if (nowyTytul) {
    xSemaphoreTake(mutexTytul, portMAX_DELAY);
    tytul = tytulBuf;
    xSemaphoreGive(mutexTytul);
    nowyTytul = false;
    odswiezTytul = true;
    kasetaOdPoczatku();                          // nowy utwór = taśma od początku
  }
  odswiezLewy(sekunda);
  odswiezPrawy();
  odswiezTytul = false;
}

// =====================================================================
//                           SETUP / LOOP
// =====================================================================
// Zwraca true, jeśli właśnie skalibrowano (wynik trzeba zapisać)
bool kalibruj(lgfx::LGFX_Device& d, uint16_t* kal, int nr) {
  bool brak = true;
  for (int i = 0; i < 8; i++) if (kal[i]) brak = false;
  if (brak) {
    d.fillScreen(TFT_BLACK);
    d.setTextColor(TFT_WHITE);
    d.setTextDatum(middle_center);
    d.setFont(&fonts::Font2);
    d.drawString("Kalibracja: dotknij strzalek", d.width() / 2, d.height() / 2);
    d.calibrateTouch(kal, TFT_WHITE, TFT_BLACK, 20);
    Serial.printf("Kalibracja ekranu %d: {", nr);
    for (int i = 0; i < 8; i++) { Serial.print(kal[i]); if (i < 7) Serial.print(", "); }
    Serial.printf("}   <- wpisz do %s\n", nr == 1 ? "kalibracja.h" : "kalibracja2.h");
    d.fillScreen(TFT_BLACK);
  }
  d.setTouchCalibrate(kal);
  return brak;
}

void zapiszKalibracje() {
  Preferences p;
  p.begin("sparrow", false);
  p.putBytes("kal1ips", KALIBRACJA, sizeof(KALIBRACJA));     // nowe klucze: stare kalibracje (ILI9341) pomijamy
  p.putBytes("kal2ips", KALIBRACJA2, sizeof(KALIBRACJA2));
  p.end();
  Serial.println("Kalibracja zapisana");
}

// Kalibracja z menu (Ustawienia > Ekran): oba ekrany po kolei, wynik zapisany w pamięci ESP
void kalibrujEkrany() {
  memset(KALIBRACJA, 0, sizeof(KALIBRACJA));
  memset(KALIBRACJA2, 0, sizeof(KALIBRACJA2));
  tft2.fillScreen(TFT_BLACK);
  kalibruj(tft, KALIBRACJA, 1);
  tft.setFont(&fonts::Font2);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(middle_center);
  tft.drawString("Teraz prawy ekran", E_W / 2, 120);
  kalibruj(tft2, KALIBRACJA2, 2);
  zapiszKalibracje();
  tAktywnosci = millis();
  tft.fillScreen(TFT_BLACK);
  tft2.fillScreen(TFT_BLACK);
  odswiezStan = odswiezNaglowekP = true;
  zmienZakladke(Z_USTAWIENIA);
  zmienWidok(widok);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  // Po wybudzeniu z głębokiego snu: zwalniamy podtrzymanie pinów podświetlenia
  gpio_hold_dis((gpio_num_t)PIN_TFT_BL);
  gpio_hold_dis((gpio_num_t)P2_BL);
  gpio_deep_sleep_hold_dis();
  ledStbyStart();
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) Serial.println("Obudzone pokretlem");
  opcjeWczytaj();                                     // opcje z menu Ustawienia
  ledStbyUstaw(opc.ledStby);                         // przy starcie radio jeszcze nie gra
  {                                                  // ostatnia stacja i głośność, kalibracja z menu
    Preferences p;
    p.begin("sparrow", true);
    stacja   = opc.stacjaStart ? 0 : p.getInt("stacja", 0);
    glosnosc = p.getInt("glosnosc", glosnosc);
    if (opc.glosStart >= 0) glosnosc = opc.glosStart;
    glosnosc = constrain(glosnosc, 0, (int)opc.glosMax);
    uint16_t k[8];
    if (p.getBytes("kal1ips", k, sizeof(k)) == sizeof(k)) memcpy(KALIBRACJA, k, sizeof(k));
    if (p.getBytes("kal2ips", k, sizeof(k)) == sizeof(k)) memcpy(KALIBRACJA2, k, sizeof(k));
    p.end();
  }
  {                                                  // sieć Wi-Fi: zapisana z menu, inaczej z sekrety.h
    Preferences p;
    p.begin("wifi", true);
    wifiSsid  = p.getString("ssid", SIEC_DOMYSLNA);
    wifiHaslo = p.getString("haslo", HASLO_DOMYSLNE);
    p.end();
  }
  Serial.printf("PSRAM: %u bajtow\n", ESP.getPsramSize());
  przygotujListe();
  Serial.printf("Stacji na liscie: %d\n", liczbaStacji);
  eqWczytaj();

  // Oba dotyki mają osobne CS - oba wyłączone, zanim ruszy którykolwiek
  // Obraz i dotyk każdego ekranu siedzą na jednej szynie SPI: wszystkie CS wyłączone przed startem
  for (int pin : {PIN_TFT_CS, PIN_T_CS, P2_CS, P2_T_CS, SD_CS}) { if (pin >= 0) { pinMode(pin, OUTPUT); digitalWrite(pin, HIGH); } }

  // Karta SD startuje PIERWSZA, zanim ekran wyśle cokolwiek po wspólnych liniach:
  // świeżo zasilona karta jest w trybie SD i ruch ekranu na CLK/MOSI mógłby ją rozregulować.
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI);
  kartaStart();                                      // karta SD (nagrania)

  tft.init();
  tft.setRotation(ROTACJA_EKRANU1);
  tft2.init();
  tft2.setRotation(ROTACJA_EKRANU2);
  tft.fillScreen(TFT_BLACK);
  tft2.fillScreen(TFT_BLACK);
  startPodswietlenia(opc.jasnosc);
  enk.start();

  bool k1 = kalibruj(tft, KALIBRACJA, 1);
  bool k2 = kalibruj(tft2, KALIBRACJA2, 2);
  if (k1 || k2) zapiszKalibracje();                  // pierwsza kalibracja zostaje w pamięci

  if (!kartaOk) kartaStart();                        // druga próba już przy działających ekranach
  nagraniaWczytaj();

  // Ekran startowy na obu ekranach podczas łączenia z Wi-Fi (min. 2,5 s)
  uint32_t tStart = millis();
  ekranStartowy(tft, WERSJA);
  ekranStartowy(tft2, WERSJA);
  napisStartowy(tft, "Laczenie z Wi-Fi...");
  WiFi.setHostname("sparrow");                       // przed WiFi.mode
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    wifiPowod = info.wifi_sta_disconnected.reason;
    Serial.printf("Wi-Fi: rozlaczono, powod %u\n", wifiPowod);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  if (wifiSsid.length()) WiFi.begin(wifiSsid.c_str(), wifiHaslo.c_str());
  else napisStartowy(tft, "Brak zapisanej sieci Wi-Fi");
  // Czekamy najwyżej 20 s - bez sieci otwiera się wybór sieci w Ustawieniach
  while (wifiSsid.length() && WiFi.status() != WL_CONNECTED && millis() - tStart < 20000) {
    klatkaStartowa(tft); klatkaStartowa(tft2); diodaPokaz(D_LACZENIE); delay(40);
  }
  bool wifiOk = WiFi.status() == WL_CONNECTED;
  if (wifiOk) {
    Serial.printf("Wi-Fi OK, IP: %s\n", WiFi.localIP().toString().c_str());
    napisStartowy(tft, "Wi-Fi OK  " + WiFi.localIP().toString());
  } else {
    Serial.println("Brak Wi-Fi - otwieram wybor sieci");
    napisStartowy(tft, "Brak Wi-Fi - wybierz siec");
  }
  napisStartowy(tft2, POGODA_MIASTO);
  while (millis() - tStart < 2500) { klatkaStartowa(tft); klatkaStartowa(tft2); delay(40); }

  configTzTime(STREFA_CZASU, "pool.ntp.org", "time.google.com");
  startPogody();

  startEkranu();
  tft.fillScreen(TFT_BLACK);
  tft2.fillScreen(TFT_BLACK);
  zmienZakladke(Z_RADIO);
  zmienWidok(opc.widokStart);

  Audio::audio_info_callback = my_audio_info;
  audio.settings.SPECTRUM   = true;    // analizator widma
  audio.settings.VU_LEVEL   = true;    // wskaźnik VU
  audio.settings.IIR_FILTER = false;   // wbudowany 3-pasmowy filtr wyłączony - mamy własny korektor
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(glosnosc);
  audio.setBalance(opc.balans);

  kolejkaAudio = xQueueCreate(16, sizeof(PolecenieAudio));
  mutexTytul   = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(zadanieAudio, "audio", 12288, nullptr, 2, nullptr, 0);

  tAktywnosci = millis();
  if (wifiOk) grajStacje(stacja);
  else {
    pauza = true;                                    // bez sieci nie łączymy ze stacją
    zmienZakladke(Z_USTAWIENIA);
    otworzWifi();
  }
}

void loop() {
  obsluzDotyk();
  obsluzPokretlo();
  obsluzSerial();
  sprawdzUsypianie();
  sprawdzWygaszacz();
  sprawdzAutoWidok();
  eqZapiszJesliTrzeba();
  opcjeZapiszJesliTrzeba();
  aktualizujDiode();
  odswiezEkrany();

  // Ponowne łączenie po zerwaniu Wi-Fi lub strumienia
  static uint32_t sprawdzWifi = 0;
  if (millis() - sprawdzWifi > 10000) {
    sprawdzWifi = millis();
    if (wifiZajete) {
      // skanowanie / łączenie z menu Ustawienia - nie przeszkadzamy
    } else if (WiFi.status() != WL_CONNECTED) {
      // begin() w trakcie trwającej próby kończy się błędem "sta is connecting, cannot set config",
      // dlatego najpierw przerywamy bieżącą próbę
      if (wifiSsid.length()) {
        Serial.printf("Wi-Fi zerwane (powod %u), lacze ponownie z %s...\n", wifiPowod, wifiSsid.c_str());
        WiFi.disconnect(false, false);
        delay(100);
        WiFi.begin(wifiSsid.c_str(), wifiHaslo.c_str());
      }
    } else if (!graPlik && !pauza && !audio.isRunning() && millis() - tPolaczenia > 15000) {
      grajStacje(stacja);
    }
  }
  // Koniec nagrania z karty -> powrót do stacji
  if (graPlik && !pauza && !audio.isRunning() && millis() - tPolaczenia > 3000) {
    Serial.println("Koniec nagrania - wracam do stacji");
    grajStacje(stacja);
  }

  vTaskDelay(2);
}
