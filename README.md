# yoradio_sparrow

Autorskie radio internetowe na ESP32-S3 (w stylu yoRadio): dwa ekrany dotykowe 2,8″,
jedno pokrętło, przetwornik PCM5102, obudowa drukowana w 3D.

## Zawartość

- [`radio_etap4/`](radio_etap4) – oprogramowanie (Arduino, v1.0). Lewy ekran: sterowanie
  (Radio, Lista, Ulubione, Korektor, Ustawienia). Prawy ekran: Zegar, Pogoda, Analizator, VU, Kaseta.
  Piny, biblioteki i pierwsze uruchomienie: [radio_etap4/README.md](radio_etap4/README.md).
- [`obudowa_v0.7/`](obudowa_v0.7) – obudowa 225 × 160 × 70 mm: STEP, STL każdej części
  (drukowane licem do stołu, bez podpór) i skrypt CadQuery w `zrodlo/`.
  Opis zmian: [obudowa_v0.7/README.md](obudowa_v0.7/README.md).

## Sprzęt

- ESP32-S3-N8R2 (DevKitC-1, 8 MB flash, 2 MB PSRAM) na płytce z zaciskami śrubowymi
- 2 × wyświetlacz 2,8″ TFT 240×320 ILI9341 + dotyk XPT2046 („2.8 TFT SPI 240X320 V1.2”)
- PCM5102 (PCM5102MK 2.0) z wyjściem RCA
- enkoder EC11 z przyciskiem, gniazdo zasilania USB-C 5 V

## Kompilacja

Arduino IDE / arduino-cli, rdzeń esp32 4.0.0, LovyanGFX 1.3.0, ESP32-audioI2S 4.0.1.
Płytka: ESP32S3 Dev Module, PSRAM: QSPI PSRAM, Flash 8MB, Partition: 8M with spiffs,
USB CDC On Boot: Enabled.

Pliki z danymi prywatnymi (`sekrety.h`, `stacje.h`, `kalibracja*.h`) nie są w repozytorium –
utwórz je według plików `*_przyklad.h`.
