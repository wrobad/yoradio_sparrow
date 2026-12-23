# Radio Sparrow – etap 0.2: menu Ustawienia i Wi-Fi z ekranu

Sprzęt jak w etapie 0.1 (obudowa 0.1): dwa ekrany ILI9341 2,8″ z dotykiem i jedno pokrętło.

## Nowe w 0.2

- **Ustawienia z kategoriami**: po lewej Dźwięk, Ekran, Dioda, Radio, Sieć, System, po prawej pozycje.
  Obsługa dotykiem (kategoria, pozycja, przyciski − / +) albo pokrętłem: obrót = wybór,
  wciśnięcie = wejdź / zmień (przy liczbach: tryb zmiany, obrót zmienia wartość), przytrzymanie = wstecz.
  - Dźwięk: korektor, głośność na start, głośność maks., balans
  - Ekran: jasność, wygaszacz (po ilu minutach i do ilu %), widok na start, auto-zmiana widoku, kalibracja dotyku
  - Dioda: tryb (stała / stan radia / wyłączona), kolor, jasność, gaśnie z wygaszaczem, test
  - Radio: wyłącznik czasowy, stacja na start, wyłączanie pokrętłem (3 s), ulubione
  - Sieć: stan, sygnał, IP, wybór sieci, zapomnij sieć
  - System: wersja, pamięć, czas pracy, restart, ustawienia fabryczne
- **Wi-Fi z ekranu**: lista znalezionych sieci (od najsilniejszej), hasło z klawiatury ekranowej
  albo pokrętłem (kursor po klawiszach). Udane połączenie zapisuje się w pamięci ESP.
  Bez sieci (lub gdy nie połączy się w 20 s) radio samo otwiera wybór sieci.
- **Dioda stand-by na przodzie** (GPIO46, zwykła LED 3 mm z opornikiem 100 Ω do GND): świeci, gdy radio
  nie gra (pauza, wyłącznik czasowy, wyłączone gałką – także w głębokim śnie), gaśnie, gdy gra.
  Włącza się i wyłącza w Ustawienia > Dioda > „Dioda stand-by (przod)”.
- `sekrety.h` jest teraz opcjonalny – sieć zapisana z menu ma pierwszeństwo.
- Opcje zapisują się w pamięci ESP (Preferences, przestrzeń `sparrow`) 2 s po zmianie;
  kalibracja z menu też (`kal1`, `kal2`), nadpisuje pliki `kalibracja*.h`.

## Mapa ekranów

![Mapa ekranów](podglad/mapa_ekranow.png)

Wszystkie ekrany osobno są w folderze [`podglad/`](podglad): `lewy_*` (zakładki lewego ekranu),
`ustawienia_*` (kategorie menu, wybór sieci, hasło, pytanie Tak/Nie) i `prawy_*` (widoki prawego ekranu).
Obrazy pochodzą z podglądu ekranów (dane przykładowe), układ i napisy są takie jak w radiu.

| Lewy ekran | | | | |
|---|---|---|---|---|
| ![](podglad/lewy_1_radio.png) Radio | ![](podglad/lewy_2_lista.png) Lista | ![](podglad/lewy_3_ulubione.png) Ulubione | ![](podglad/lewy_4_korektor.png) Korektor | ![](podglad/lewy_5_ustawienia.png) Ustawienia |

| Ustawienia | | | | | |
|---|---|---|---|---|---|
| ![](podglad/ustawienia_1_dzwiek.png) Dźwięk | ![](podglad/ustawienia_2_ekran.png) Ekran | ![](podglad/ustawienia_3_dioda.png) Dioda | ![](podglad/ustawienia_4_radio.png) Radio | ![](podglad/ustawienia_5_siec.png) Sieć | ![](podglad/ustawienia_6_system.png) System |
| ![](podglad/ustawienia_wifi_wybor_sieci.png) Wybór sieci | ![](podglad/ustawienia_wifi_haslo.png) Hasło Wi-Fi | ![](podglad/ustawienia_pytanie.png) Pytanie Tak/Nie | | | |

| Prawy ekran | | | | |
|---|---|---|---|---|
| ![](podglad/prawy_1_zegar.png) Zegar | ![](podglad/prawy_2_pogoda.png) Pogoda | ![](podglad/prawy_3_analizator.png) Analizator | ![](podglad/prawy_4_vu.png) VU | ![](podglad/prawy_5_kaseta.png) Kaseta |

## Co jest na ekranach

**Lewy ekran – sterowanie** (5 zakładek): Radio, Lista, Ulubione, Korektor, Ustawienia.
Zakładka Radio nie ma już widma: pokazuje grupę, stację, wykonawcę, przewijany tytuł,
dane strumienia (kodek, kb/s, kHz, bufor), głośność i 5 przycisków.

**Prawy ekran – wyświetlacz** (5 widoków): Zegar, Pogoda, Analizator, VU, Kaseta.
Kaseta ma stację i tytuł na naklejce; gdy radio gra, szpule się kręcą, a taśma
przewija się z lewej na prawą w trakcie utworu (nowy utwór = od początku).
Na górze zawsze grająca stacja i aktualna temperatura. Widok zmienia się dotykiem paska
na dole, dotknięciem samego widoku (następny) albo podwójnym wciśnięciem pokrętła.

## Pokrętło

| Ruch | Działanie |
|---|---|
| obrót | głośność (w Liście: wybór stacji, w Korektorze: wartość wybranego pasma) |
| krótkie wciśnięcie | pauza / graj; podczas wyboru stacji: włącz wybraną od razu |
| długie wciśnięcie | tryb wyboru stacji: obrót przełącza, wciśnięcie albo 1,5 s bez ruchu zatwierdza |
| podwójne wciśnięcie | następny widok prawego ekranu |
| przytrzymanie 3 s | wyłączenie: „Do widzenia”, ekrany i dioda gasną, ESP w głębokim śnie; wciśnięcie pokrętła włącza radio z ostatnią stacją i głośnością |

Przytrzymanie 3 s można wyłączyć w Ustawienia > Radio. W zakładce Ustawienia pokrętło steruje menu.

## Pogoda

Z Open-Meteo (bez klucza i konta), co 15 minut, dla miasta z `pogoda.h`:
`POGODA_MIASTO`, `POGODA_SZEROKOSC`, `POGODA_DLUGOSC` (teraz Sucha Beskidzka 49.74, 19.60).
Nie trzeba żadnej dodatkowej biblioteki.

## Piny (ustalone 2026-12-20, wszystkie w `piny.h`)

| Ekran 1 (lewy, SPI2) | CS | RST | DC | MOSI | SCK | LED | T_CLK | T_CS | T_DIN | T_DO |
|---|---|---|---|---|---|---|---|---|---|---|
| GPIO | 1 | 2 | 42 | 41 | 40 | 39 | 38 | 37 | 36 | 35 |

| Ekran 2 (prawy, SPI3) | CS | RST | DC | MOSI | SCK | LED | T_CLK | T_CS | T_DIN | T_DO |
|---|---|---|---|---|---|---|---|---|---|---|
| GPIO | 4 | 5 | 6 | 7 | 15 | 16 | 17 | 18 | 8 | 3 |

| Funkcja | GPIO |
|---|---|
| PCM5102: BCK / DIN / LCK | 12 / 13 / 14 |
| Pokrętło: A / B / SW | 11 / 10 / 9 |
| Dioda RGB na płytce (tryb i kolor w Ustawienia > Dioda) | 48 |
| Dioda stand-by na przodzie (LED 3 mm przez opornik 100 Ω do GND) | 46 |
| Zarezerwowane: pilot IR (pin RTC, budzenie) / karta SD (SD_CS) | 21 / 47 |
| Wolne | 19/20 = natywne USB |

MISO i T_IRQ obu ekranów niepodłączone. Oba ekrany zasilane z 5 V (VCC, zworka J1 rozwarta),
logika 3,3 V. Oba ekrany mają `ROTACJA` 3. Dotyki obu ekranów to programowe SPI na osobnych
kanałach LovyanGFX (spi_host -1 i -2).

## Pierwsze uruchomienie

1. Utwórz `stacje.h` (wzór: `stacje_przyklad.h`). `sekrety.h` nie jest potrzebny – sieć wybierzesz na ekranie.
   Bez `kalibracja.h`/`kalibracja2.h` ekrany poproszą o kalibrację (można ją też powtórzyć z Ustawienia > Ekran).
2. Prawy ekran nie ma jeszcze kalibracji, więc przy starcie poprosi o dotknięcie strzałek.
   Liczby z Serial Monitora (`Kalibracja ekranu 2: {...}`) wpisz do nowego pliku
   `kalibracja2.h` (wzór: `kalibracja2_przyklad.h`).
3. Jeśli lewy ekran po montażu w obudowie źle trafia dotykiem, wyzeruj liczby w
   `kalibracja.h` – skalibruje się na nowo.

Biblioteki i ustawienia płytki bez zmian: LovyanGFX, ESP32-audioI2S;
ESP32S3 Dev Module, PSRAM: QSPI PSRAM, Flash 8MB, Partition: 8M with spiffs.

## Pliki

- `radio_etap_0.2.ino` – główny program: dotyk obu ekranów, pokrętło, wygaszacz, odświeżanie
- `ustawienia.h` – menu Ustawienia, wybór sieci Wi-Fi, klawiatura; `opcje.h` – zapisywane opcje
- `piny.h`, `lgfx_config.h` (oba ekrany), `podswietlenie.h`, `enkoder.h`, `dioda.h`
- `stan.h` – stacje, zakładki lewe, widoki prawe
- `ekran.h` – kolory, ikony, paski zakładek, zakładka Radio, ekran startowy
- `zakladki.h` – Lista, Ulubione; `korektor.h` – korektor
- `prawy.h` – pasek prawego ekranu; `widoki.h` – Zegar i VU; `kaseta.h`; `analizator.h`; `pogoda.h`
