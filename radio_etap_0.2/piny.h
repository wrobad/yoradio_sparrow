// =====================================================================
//   WSZYSTKIE PINY RADIA W JEDNYM MIEJSCU  (ESP32-S3-N8R2)
//   Zmieniasz podłączenie -> zmieniasz tylko ten plik.
//
//   UWAGA: etap 0.1 - piny ustalone 2026-12-20 (radio zmontowane w obudowie 0.1)
//   w nowej obudowie (dwa ekrany 2.8" + jedno pokrętło).
// =====================================================================
#pragma once

// ---------- Ekran 1 (LEWY, sterowanie): 2.8" ILI9341 z dotykiem XPT2046 ----------
// USTALONE 2026-12-19: prawa listwa płytki, kolejno od góry 1 2 42 41 40 39 38 37 36 35
// (VCC -> 3.3, GND -> GND osobnymi przewodami; SDO(MISO) i T_IRQ niepodłączone)
//   pin ekranu:  CS  RESET DC  SDI(MOSI) SCK  LED  T_CLK T_CS T_DIN T_DO
//   GPIO:         1   2    42  41        40   39   38    37   36    35
// Szyna SPI2
#define PIN_TFT_CS     1
#define PIN_TFT_RST    2
#define PIN_TFT_DC    42
#define PIN_MOSI      41
#define PIN_SCK       40
#define PIN_TFT_BL    39     // podświetlenie (LED), świeci stanem wysokim
#define PIN_MISO      -1     // SDO(MISO) niepodłączone
// Dotyk ekranu 1 (programowe SPI)
#define PIN_T_CLK     38     // dotyk ekranu 1 (dioda RGB jest na 48, nie na 38)
#define PIN_T_CS      37
#define PIN_T_DIN     36
#define PIN_T_DO      35

// ---------- Ekran 2 (PRAWY, wyświetlacz): 2.8" ILI9341 z dotykiem XPT2046 ----------
// USTALONE 2026-12-20 (ostatecznie): lewa listwa płytki od góry: 4 5 6 7 15 16 17 18 8 3
// (VCC -> 3.3, GND -> GND; SDO(MISO) i T_IRQ niepodłączone)
//   pin ekranu:  CS  RESET DC  SDI(MOSI) SCK  LED  T_CLK T_CS T_DIN T_DO
//   GPIO:         4   5     6   7        15   16   17    18   8     3
// Osobna szyna SPI3
#define P2_CS          4
#define P2_RST         5
#define P2_DC          6
#define P2_MOSI        7     // SDI(MOSI)
#define P2_SCK        15     // SCK
#define P2_MISO       -1     // SDO(MISO) niepodłączone
#define P2_BL         16     // LED ekranu 2, świeci stanem wysokim
// Dotyk ekranu 2 (programowe SPI, własne piny)
#define P2_T_CLK      17
#define P2_T_CS       18
#define P2_T_DIN       8
#define P2_T_DO        3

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
// GPIO46 -> opornik 100 Ω -> anoda (dłuższa nóżka) diody, katoda -> GND.
// Świeci, gdy radio nie gra (pauza, uśpienie, wyłączone gałką), gaśnie, gdy gra.
// (GPIO46 to pin startowy: dioda z opornikiem do GND trzyma go nisko, a tak ma być przy starcie)
#define PIN_LED_STBY  46     // -1 = brak diody

// ---------- Wolne / zarezerwowane ----------
// 21 - na odbiornik pilota IR (pin RTC: może budzić radio z głębokiego snu)
// 47 - na kartę SD (SD_CS)
// 19, 20 - linie natywnego USB (wolno, jeśli wgrywasz przez gniazdo COM/UART)
//
// Nie używać: 0, 45 (piny startowe), 43, 44 (TX/RX - programowanie), 26-32 (pamięć Flash/PSRAM)
