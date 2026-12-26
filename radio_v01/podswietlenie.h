// Podświetlenie obu ekranów (PWM przez LEDC rdzenia Arduino ESP32 3.x)
// Oba ekrany świecą stanem wysokim i mają tę samą jasność.
// Jeśli LED obu ekranów jest na jednym pinie (P2_BL == PIN_TFT_BL), sterujemy jednym pinem.
#pragma once
#include <Arduino.h>
#include "piny.h"

#define BL_FREQ      25000  // Hz (powyżej słyszalnego - 5 kHz dawało pisk w głośnikach)
#define BL_ROZDZ     8      // bitów -> jasność 0..255
#define BL_WSPOLNY   (P2_BL == PIN_TFT_BL)

static bool    blPwmOk  = false, bl2PwmOk = false;
static uint8_t blJasnosc = 200;

inline void ustawJasnosc(int j) {
  blJasnosc = constrain(j, 0, 255);
  if (blPwmOk)  ledcWrite(PIN_TFT_BL, blJasnosc);
  else          digitalWrite(PIN_TFT_BL, blJasnosc > 0 ? HIGH : LOW);
  if (BL_WSPOLNY) return;
  if (bl2PwmOk) ledcWrite(P2_BL, blJasnosc);
  else          digitalWrite(P2_BL, blJasnosc > 0 ? HIGH : LOW);
}

inline void startPodswietlenia(int jasnosc = 200) {
  blPwmOk = ledcAttach(PIN_TFT_BL, BL_FREQ, BL_ROZDZ);
  if (!blPwmOk) pinMode(PIN_TFT_BL, OUTPUT);
  if (!BL_WSPOLNY) {
    bl2PwmOk = ledcAttach(P2_BL, BL_FREQ, BL_ROZDZ);
    if (!bl2PwmOk) pinMode(P2_BL, OUTPUT);
  }
  Serial.printf("Podswietlenie PWM: ekran1 %s, ekran2 %s\n", blPwmOk ? "OK" : "wl/wyl",
                BL_WSPOLNY ? "wspolny pin" : (bl2PwmOk ? "OK" : "wl/wyl"));
  ustawJasnosc(jasnosc);
}
