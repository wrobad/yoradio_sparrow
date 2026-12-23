// Dioda RGB na płytce (WS2812, pin PIN_RGB). Tryb, kolor i jasność ustawia się w menu
// Ustawienia > Dioda (opcje.h):
//   Stała           - świeci wybranym kolorem
//   Wskaźnik stanu  - zielona gra, żółta mały bufor, żółta migająca łączenie, czerwona brak Wi-Fi,
//                     czerwona migająca stacja nie odpowiada, niebieska pauza, fioletowa wyciszone
//   Wyłączona
// W uśpieniu zawsze zgaszona; przy wygaszaczu gaśnie, jeśli tak ustawiono.
#pragma once
#include <Arduino.h>
#include "piny.h"
#include "opcje.h"

static uint32_t diodaKolor = 0xFFFFFFFF;

inline void diodaUstaw(uint8_t r, uint8_t g, uint8_t b) {
  if (PIN_RGB < 0) return;                     // dioda wyłączona w piny.h
  uint16_t j = opc.diodaProc * 255 / 100;
  r = r * j / 255; g = g * j / 255; b = b * j / 255;
  uint32_t k = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  if (k == diodaKolor) return;                 // wysyłamy tylko przy zmianie
  diodaKolor = k;
  rgbLedWrite(PIN_RGB, r, g, b);
}

// Dioda stand-by na przodzie (PIN_LED_STBY w piny.h)
inline void ledStbyStart() {
  if (PIN_LED_STBY < 0) return;
  gpio_hold_dis((gpio_num_t)PIN_LED_STBY);           // po wybudzeniu z głębokiego snu
  pinMode(PIN_LED_STBY, OUTPUT);
}
inline void ledStbyUstaw(bool wl) {
  if (PIN_LED_STBY < 0) return;
  static int8_t ost = -1;
  if (ost == (int8_t)wl) return;
  ost = wl;
  digitalWrite(PIN_LED_STBY, wl ? HIGH : LOW);
}

enum StanDiody { D_GRA, D_SLABY_BUFOR, D_LACZENIE, D_BRAK_WIFI, D_BLAD_STACJI, D_PAUZA, D_WYCISZONE, D_USPIONE };

inline void diodaPokaz(StanDiody s) {
  if (tTestDiody && (int32_t)(tTestDiody - millis()) > 0) {      // test: tęcza
    static const uint8_t T[6][3] = {{255,0,0},{255,150,0},{0,255,0},{0,200,255},{0,0,255},{150,0,255}};
    const uint8_t* c = T[(millis() / 400) % 6];
    diodaUstaw(c[0], c[1], c[2]);
    return;
  }
  tTestDiody = 0;
  if (s == D_USPIONE || opc.diodaTryb == 2 || (wygaszony && opc.diodaWygasz)) { diodaUstaw(0, 0, 0); return; }
  if (opc.diodaTryb == 0) {
    const KolorDiody& k = KOLORY_DIODY[opc.diodaKolor % LICZBA_KOLOROW];
    diodaUstaw(k.r, k.g, k.b);
    return;
  }
  bool miga = (millis() / 400) % 2;            // miganie co 0,4 s
  switch (s) {
    case D_GRA:         diodaUstaw(0, 255, 0);   break;
    case D_SLABY_BUFOR: diodaUstaw(255, 160, 0); break;
    case D_LACZENIE:    miga ? diodaUstaw(255, 160, 0) : diodaUstaw(0, 0, 0); break;
    case D_BRAK_WIFI:   diodaUstaw(255, 0, 0);   break;
    case D_BLAD_STACJI: miga ? diodaUstaw(255, 0, 0) : diodaUstaw(0, 0, 0); break;
    case D_PAUZA:       diodaUstaw(0, 0, 255);   break;
    case D_WYCISZONE:   diodaUstaw(160, 0, 255); break;
    default:            diodaUstaw(0, 0, 0);     break;
  }
}
