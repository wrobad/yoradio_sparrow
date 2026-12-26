# yoradio_sparrow

Autorskie radio internetowe na ESP32-S3 (w stylu yoRadio): dwa ekrany dotykowe 2,8″,
jedno pokrętło, przetwornik PCM5102, obudowa drukowana w 3D.

![Mapa ekranów radia](radio_v01/podglad/mapa_ekranow.png)

Mapa wszystkich ekranów i sposób poruszania się po nich (lewy ekran: sterowanie, prawy: wyświetlacz,
menu Ustawienia, pokrętło). Każdy ekran osobno: [radio_v01/podglad](radio_v01/podglad).

## Zawartość (wersja ostateczna v01, 2026-12-26)

- [`radio_v01/`](radio_v01) – oprogramowanie wgrane do radia (dawniej radio_etap_0.4): ekrany IPS Waveshare 19804,
  dioda stand-by na GPIO17, karta SD (SD_CS GPIO38, nagrywanie jeszcze nieuruchomione). Opis: [radio_v01/README.md](radio_v01/README.md).
- [`obudowa_v01/`](obudowa_v01) – obudowa 225 × 160 × 70 mm: przód jedną płytą, boki przykręcane z boku,
  pokrywa bez wkrętów na wierzchu, WAGO przewodami do góry. STEP, STL, skrypt CadQuery w `zrodlo/`.
  Opis: [obudowa_v01/README.md](obudowa_v01/README.md).

Starsze wersje są w historii repozytorium.

## Sprzęt

- ESP32-S3-N8R2 (DevKitC-1, 8 MB flash, 2 MB PSRAM) na płytce z zaciskami śrubowymi
- 2 × Waveshare Pico-ResTouch-LCD-2.8 (19804): IPS 240×320 ST7789 + dotyk rezystancyjny XPT2046
- PCM5102 (PCM5102MK 2.0) z wyjściem RCA
- enkoder EC11 z przyciskiem, gniazdo zasilania USB-C 5 V

## Kompilacja

Arduino IDE / arduino-cli, rdzeń esp32 4.0.0, LovyanGFX 1.3.0, ESP32-audioI2S 4.0.1.
Płytka: ESP32S3 Dev Module, PSRAM: QSPI PSRAM, Flash 8MB, Partition: 8M with spiffs,
USB CDC On Boot: Enabled.

Pliki z danymi prywatnymi (`sekrety.h`, `stacje.h`, `kalibracja*.h`) nie są w repozytorium –
utwórz je według plików `*_przyklad.h`. Od 0.2 `sekrety.h` jest opcjonalny (Wi-Fi z ekranu).

## Wersje

**v01 (2026-12-26)** to wersja ostateczna: `radio_v01` + `obudowa_v01`. Wszystkie wcześniejsze wersje (radio_etap_0.1–0.4, obudowy) są w historii repozytorium.
