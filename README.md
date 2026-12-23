# yoradio_sparrow

Autorskie radio internetowe na ESP32-S3 (w stylu yoRadio): dwa ekrany dotykowe 2,8″,
jedno pokrętło, przetwornik PCM5102, obudowa drukowana w 3D.

![Mapa ekranów radia](radio_etap_0.2/podglad/mapa_ekranow.png)

Mapa wszystkich ekranów i sposób poruszania się po nich (lewy ekran: sterowanie, prawy: wyświetlacz,
menu Ustawienia, pokrętło). Każdy ekran osobno: [radio_etap_0.2/podglad](radio_etap_0.2/podglad).

## Zawartość

- [`radio_etap_0.4/`](radio_etap_0.4) – nagrywanie stacji na kartę SD, lista nagrań (odtwarzanie, usuwanie).
  Opis i podłączenie karty: [radio_etap_0.4/README.md](radio_etap_0.4/README.md).
- [`radio_etap_0.3/`](radio_etap_0.3) – działające oprogramowanie na ekrany IPS Waveshare 19804 (ST7789 + XPT2046).
- [`radio_etap_0.2/`](radio_etap_0.2) – działające oprogramowanie na ekrany ILI9341: menu Ustawienia
  (kategorie Dźwięk, Ekran, Dioda, Radio, Sieć, System) i wybór sieci Wi-Fi z ekranu z klawiaturą.
  Opis: [radio_etap_0.2/README.md](radio_etap_0.2/README.md).
- [`radio_etap_0.1/`](radio_etap_0.1) – poprzednia wersja oprogramowania (Arduino). Lewy ekran: sterowanie
  (Radio, Lista, Ulubione, Korektor, Ustawienia). Prawy ekran: Zegar, Pogoda, Analizator, VU, Kaseta.
  Piny, biblioteki i pierwsze uruchomienie: [radio_etap_0.1/README.md](radio_etap_0.1/README.md).
- [`obudowa_0.1/`](obudowa_0.1) – obudowa 225 × 160 × 70 mm: STEP, STL każdej części
  (drukowane licem do stołu, bez podpór) i skrypt CadQuery w `zrodlo/`.
  Opis zmian: [obudowa_0.1/README.md](obudowa_0.1/README.md).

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
utwórz je według plików `*_przyklad.h`. Od 0.2 `sekrety.h` jest opcjonalny (Wi-Fi z ekranu).

## Wersje

Stan z 2026-12-20 (radio zmontowane i działające) to **radio_etap_0.1** oprogramowania i **obudowa_0.1**.
2026-12-21: **radio_etap_0.2** (menu Ustawienia z kategoriami, Wi-Fi z ekranu) – wgrane i sprawdzone w radiu.
Wcześniejsze próby (radio_etap_0.1–3 dla starego sprzętu, obudowy v0.1–v0.7) są w historii repozytorium.
