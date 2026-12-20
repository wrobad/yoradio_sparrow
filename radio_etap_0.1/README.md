# Radio Sparrow – etap 0.1: dwa ekrany 2,8″ i jedno pokrętło

Układ z obudowy 0.1: dwa takie same ekrany ILI9341 2,8″ z dotykiem obok siebie
i jedno pokrętło. Pasek 2,25″ i drugi enkoder zniknęły.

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

Jasność obu ekranów ustawia się suwakiem w zakładce Ustawienia.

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
| Dioda RGB na płytce (stale niebieska, `DIODA_NIEBIESKA` w `dioda.h`) | 48 |
| Wolne | 46, 47, 21 (19/20 = natywne USB) |

MISO i T_IRQ obu ekranów niepodłączone. Oba ekrany zasilane z 5 V (VCC, zworka J1 rozwarta),
logika 3,3 V. Oba ekrany mają `ROTACJA` 3. Dotyki obu ekranów to programowe SPI na osobnych
kanałach LovyanGFX (spi_host -1 i -2).

## Pierwsze uruchomienie

1. Utwórz `sekrety.h`, `stacje.h` (wzory: `*_przyklad.h`). Bez `kalibracja.h`/`kalibracja2.h` ekrany poproszą o kalibrację.
2. Prawy ekran nie ma jeszcze kalibracji, więc przy starcie poprosi o dotknięcie strzałek.
   Liczby z Serial Monitora (`Kalibracja ekranu 2: {...}`) wpisz do nowego pliku
   `kalibracja2.h` (wzór: `kalibracja2_przyklad.h`).
3. Jeśli lewy ekran po montażu w obudowie źle trafia dotykiem, wyzeruj liczby w
   `kalibracja.h` – skalibruje się na nowo.

Biblioteki i ustawienia płytki bez zmian: LovyanGFX, ESP32-audioI2S;
ESP32S3 Dev Module, PSRAM: QSPI PSRAM, Flash 8MB, Partition: 8M with spiffs.

## Pliki

- `radio_etap_0.1.ino` – główny program: dotyk obu ekranów, pokrętło, odświeżanie
- `piny.h`, `lgfx_config.h` (oba ekrany), `podswietlenie.h`, `enkoder.h`, `dioda.h`
- `stan.h` – stacje, zakładki lewe, widoki prawe
- `ekran.h` – kolory, ikony, paski zakładek, zakładka Radio, ekran startowy
- `zakladki.h` – Lista, Ulubione, Ustawienia; `korektor.h` – korektor
- `prawy.h` – pasek prawego ekranu; `widoki.h` – Zegar i VU; `kaseta.h`; (`skala.h` – dawna skala, nieużywana); `analizator.h`; `pogoda.h`
