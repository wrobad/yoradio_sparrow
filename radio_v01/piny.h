// =====================================================================
//   WSZYSTKIE PINY RADIA W JEDNYM MIEJSCU  (ESP32-S3-N8R2)
//   Zmieniasz podłączenie -> zmieniasz tylko ten plik.
//
//   etap 0.3 - ekrany IPS Waveshare 19804 (piny ustalone 2026-12-23).
//   Wersja na stare ekrany ILI9341 z osobnym SPI dotyku: radio_etap_0.2.
// =====================================================================
#pragma once

// ---------- Ekrany: 2 × Waveshare 19804 (Pico-ResTouch-LCD-2.8, IPS ST7789 + dotyk XPT2046) ----------
// Obraz i dotyk każdego ekranu na JEDNEJ szynie SPI (CLK/MOSI/MISO wspólne, osobne CS).
// Zasilanie: VSYS -> 5 V, GND -> GND. TP_IRQ i linie karty SD niepodłączone.
// Pozycje na listwie ekranu (od strony USB, płytka od tyłu): DC 11, CS 12, CLK 14, MOSI 15,
// MISO 16, BL 17, RST 20 (rząd z napisami LCD_); VSYS 2, GND 3, TP_CS 20 (rząd z VSYS).

// UWAGA 2026-12-23: po podłączeniu okazało się, że ekrany są zamienione - zestawy pinów zamienione
// w programie (bez przelutowania). Lewy (patrząc od przodu, gałka po prawej) = piny 6/4/15/7/3/16/5/18.

// Ekran 1 (LEWY, sterowanie) - szyna SPI2
//   pin ekranu:  LCD_DC LCD_CS CLK MOSI MISO LCD_BL LCD_RST TP_CS
//   GPIO:           6     4    15    7    3    16     5      18
#define PIN_TFT_DC    6
#define PIN_TFT_CS     4
#define PIN_SCK       15
#define PIN_MOSI      7
#define PIN_MISO       3     // wspólne MISO obrazu i dotyku (GPIO3: pin startowy JTAG, bez eFuse bez znaczenia)
#define PIN_TFT_BL    16     // podświetlenie, świeci stanem wysokim
#define PIN_TFT_RST    5
#define PIN_T_CS      18     // TP_CS - dotyk na tej samej szynie

// Ekran 2 (PRAWY, wyświetlacz) - szyna SPI3
//   pin ekranu:  LCD_DC LCD_CS CLK MOSI MISO LCD_BL LCD_RST TP_CS
//   GPIO:          42     1    40   41   35    39     2      37
#define P2_DC          42
#define P2_CS          1
#define P2_SCK        40
#define P2_MOSI        41
#define P2_MISO       35
#define P2_BL         39
#define P2_RST         2
#define P2_T_CS       37

// Obrót ekranów: 1 albo 3 (poziomo). Jeśli obraz jest do góry nogami -> zmień na drugą wartość.
#define ROTACJA_EKRANU1  3
#define ROTACJA_EKRANU2  3

// ---------- Dźwięk: PCM5102 (I2S) - lewa listwa od spodu: LCK 14, DIN 13, BCK 12 ----------
#define I2S_BCLK      12     // BCK
#define I2S_DOUT      13     // DIN / DATA
#define I2S_LRC       14     // LCK / LRCK

// ---------- Pokrętło (jeden enkoder z przyciskiem) ----------
// Lewa listwa: S1 11, S2 10, KEY 9;  + -> 3.3, GND -> GND
#define ENC_A         11     // S1 / CLK
#define ENC_B         10     // S2 / DT
#define ENC_SW         9     // KEY / SW

// ---------- Dioda RGB na płytce (WS2812) - wskaźnik stanu radia ----------
#define PIN_RGB       48     // dioda WS2812 na płytce (tryb i kolor: Ustawienia > Dioda)

// ---------- Dioda stand-by na przodzie (zwykła LED 3 mm) ----------
// GPIO17 -> opornik 100 Ω -> anoda (dłuższa nóżka) diody, katoda -> GND.
// (24.12.2026 przeniesiona z GPIO46 - na zacisku 46 płytki nie było sygnału)
// Świeci, gdy radio nie gra (pauza, uśpienie, wyłączone gałką), gaśnie, gdy gra.
#define PIN_LED_STBY  17     // -1 = brak diody

// ---------- Karta SD w lewym ekranie Waveshare (tryb SPI, fabryczne zworki H1/H3/H4 w pozycji A) ----------
// Karta siedzi na tej samej szynie co obraz lewego ekranu (CLK 15, MOSI 7, MISO 3) - dokładamy
// tylko jeden przewód: SD_CS/D3 (rząd z VSYS, 12. pin od strony USB) -> GPIO38.
// (24.12.2026 przeniesione z GPIO47 - karta nie dostawała sygnału CS)
// SDIO_CLK, SDIO_CMD, D0, D1, D2 niepodłączone.
#define SD_CS         38     // -1 = brak karty

// ---------- Wolne / zarezerwowane ----------
// 21 - na odbiornik pilota IR (pin RTC: może budzić radio z głębokiego snu)
// 36, 8, 46, 47 - wolne (46/47: na płytce z zaciskami brak sygnału, nie używać)
// 19, 20 - linie natywnego USB (wolno, jeśli wgrywasz przez gniazdo COM/UART)
//
// Nie używać: 0, 45 (piny startowe), 43, 44 (TX/RX - programowanie), 26-32 (pamięć Flash/PSRAM)
