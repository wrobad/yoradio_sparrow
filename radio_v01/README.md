<!-- radio_v01 = radio_etap_0.4 (wgrane 2026-12-24: dioda stand-by GPIO17, SD_CS GPIO38) -->
# Radio Sparrow – etap 0.4: nagrywanie na kartę SD

Jak etap 0.3 (ekrany IPS Waveshare 19804), plus nagrywanie grającej stacji na kartę SD
w lewym ekranie i lista nagrań z odtwarzaniem i usuwaniem. Karta zostaje na stałe w radiu.

## Nowe w 0.4

- **Podłączenie karty**: czytnik na płytce lewego ekranu pracuje w trybie SPI (fabryczne zworki H1/H3/H4
  w pozycji A) na tej samej szynie co obraz tego ekranu. Wystarczy **jeden przewód: SD_CS/D3 → GPIO 38**
  (12. pin w rzędzie z VSYS, licząc od strony USB). SDIO_CLK, SDIO_CMD, D0, D1, D2 – niepodłączone.
  Schemat: [podglad/schemat_karta_sd.png](podglad/schemat_karta_sd.png). Ekran i karta korzystają z tej samej
  blokady szyny SPI, więc mogą działać jednocześnie.

- **Przycisk nagrywania** (czerwona kropka, szósty przycisk w zakładce Radio): start / stop.
  Na pasku stanu miga czerwone „REC 12:34”. Nagrywany jest strumień stacji bez przekodowania
  (plik `.mp3` / `.aac` / `.ogg` / `.flac`, tak jak nadaje stacja) do `/nagrania/RRRRMMDD_GGMM_Stacja.*`.
  Nagrywanie trwa także po zmianie stacji (nagrywa tę, którą zaczęto); kończy się przyciskiem,
  po ustawionym limicie, przy pełnej karcie albo przy wyłączeniu radia (plik zostaje zamknięty).
- **Ustawienia > Karta**: stan i pojemność karty, wolne miejsce, Nagrania (lista), Nagrywaj stację,
  Maks. długość nagrania (bez limitu / 30 / 60 / 120 / 180 min), Sprawdź kartę ponownie.
- **Lista nagrań** (cały ekran, najnowsze na górze): dotknięcie / wciśnięcie pokrętła = odtwórz,
  przycisk „Usuń” w rogu (z pytaniem Tak/Nie). Pauza działa jak w odtwarzaczu; po końcu nagrania
  radio wraca do stacji. Pasek stanu pokazuje wtedy „NAGRANIE”.
- Pierwsza kalibracja dotyku (przy starcie) zapisuje się w pamięci.

## Z etapu 0.3

- `lgfx_config.h`: Panel_ST7789 (kolory odwrócone, `EKRAN_INVERT`), dotyk na tej samej sprzętowej szynie SPI
  co obraz (`bus_shared`), lewy SPI2, prawy SPI3.
- `piny.h`: nowe piny ekranów (niżej). Zwalniają się GPIO 38, 36, 17, 8.
- Kalibracja dotyku zapisuje się pod nowymi kluczami (`kal1ips`, `kal2ips`), więc stare kalibracje są pomijane
  i przy pierwszym starcie oba ekrany poproszą o dotknięcie strzałek. Nie kopiuj starych `kalibracja*.h`.
- Jeśli kolory są w negatywie, czerwony z niebieskim zamieniony albo obraz odwrócony – patrz komentarz
  na początku `lgfx_config.h`.



Sprzęt jak w etapie 0.1 (obudowa 0.1): dwa ekrany ILI9341 2,8″ z dotykiem i jedno pokrętło.

## Z etapu 0.2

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
- **Dioda stand-by na przodzie** (GPIO17, zwykła LED 3 mm z opornikiem 100 Ω do GND): świeci, gdy radio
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

## Piny (ekrany ustalone 2026-12-23, wszystkie w `piny.h`)

| Pin ekranu Waveshare 19804 | LCD_DC | LCD_CS | CLK | MOSI | MISO | LCD_BL | LCD_RST | TP_CS |
|---|---|---|---|---|---|---|---|---|
| Ekran 1 (lewy, SPI2) | 6 | 4 | 15 | 7 | 3 | 16 | 5 | 18 |
| Ekran 2 (prawy, SPI3) | 42 | 1 | 40 | 41 | 35 | 39 | 2 | 37 |

(Lewy/prawy patrząc od przodu, gałka po prawej. Zestawy pinów zamienione w programie 2026-12-23,
bo ekrany zostały podłączone odwrotnie – bez przelutowania.)

VSYS → 5 V, GND → GND. TP_IRQ, 3V3 i linie karty SD na ekranach niepodłączone.

| Funkcja | GPIO |
|---|---|
| PCM5102: BCK / DIN / LCK | 12 / 13 / 14 |
| Pokrętło: A / B / SW | 11 / 10 / 9 |
| Dioda RGB na płytce (tryb i kolor w Ustawienia > Dioda) | 48 |
| Dioda stand-by na przodzie (LED 3 mm przez opornik 100 Ω do GND) | 46 |
| Zarezerwowane: pilot IR (pin RTC, budzenie) | 21 |
| Karta SD: SD_CS/D3 (reszta po szynie lewego ekranu) | 47 |
| Wolne | 38, 36, 17, 8; 19/20 = natywne USB |

Oba ekrany mają `ROTACJA` 3 (do sprawdzenia na nowych ekranach).

## Pierwsze uruchomienie

1. Utwórz `stacje.h` (wzór: `stacje_przyklad.h`). `sekrety.h` nie jest potrzebny – sieć wybierzesz na ekranie.
2. Przy pierwszym starcie oba ekrany po kolei poproszą o kalibrację dotyku (dotknij strzałek).
   Wynik zapisuje się w pamięci ESP; powtórzyć można z Ustawienia > Ekran > Kalibracja dotyku.

Biblioteki i ustawienia płytki bez zmian: LovyanGFX, ESP32-audioI2S;
ESP32S3 Dev Module, PSRAM: QSPI PSRAM, Flash 8MB, Partition: 8M with spiffs.

## Pliki

- `radio_v01.ino` – główny program: dotyk obu ekranów, pokrętło, wygaszacz, odświeżanie
- `nagrywanie.h` – karta SD, nagrywanie, lista nagrań
- `ustawienia.h` – menu Ustawienia, wybór sieci Wi-Fi, klawiatura; `opcje.h` – zapisywane opcje
- `piny.h`, `lgfx_config.h` (oba ekrany), `podswietlenie.h`, `enkoder.h`, `dioda.h`
- `stan.h` – stacje, zakładki lewe, widoki prawe
- `ekran.h` – kolory, ikony, paski zakładek, zakładka Radio, ekran startowy
- `zakladki.h` – Lista, Ulubione; `korektor.h` – korektor
- `prawy.h` – pasek prawego ekranu; `widoki.h` – Zegar i VU; `kaseta.h`; `analizator.h`; `pogoda.h`
