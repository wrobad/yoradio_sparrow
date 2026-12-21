// Konfiguracja wyświetlaczy (LovyanGFX)
// Ekran 1 (lewy) i ekran 2 (prawy): dwa takie same ILI9341 2.8" z dotykiem XPT2046,
// każdy na własnej szynie SPI (SPI2 i SPI3), dotyki na programowym SPI.
#pragma once
#include <LovyanGFX.hpp>

#include "piny.h"        // wszystkie piny są w piny.h

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel;
  lgfx::Bus_SPI       _bus;
  lgfx::Touch_XPT2046 _touch;

public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 27000000;   // piny przez matrycę GPIO; przy zakłóceniach obrazu -> 20000000
      cfg.freq_read   = 10000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = PIN_SCK;
      cfg.pin_mosi = PIN_MOSI;
      cfg.pin_miso = PIN_MISO;
      cfg.pin_dc   = PIN_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs   = PIN_TFT_CS;
      cfg.pin_rst  = PIN_TFT_RST;
      cfg.pin_busy = -1;
      cfg.panel_width  = 240;
      cfg.panel_height = 320;
      cfg.readable   = true;
      cfg.invert     = false;  // jeśli w teście kolory były w negatywie → true
      cfg.rgb_order  = false;  // jeśli czerwony/niebieski zamienione → true
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel.config(cfg);
    }
    // Podświetlenie NIE jest sterowane przez LovyanGFX (Light_PWM nie działa
    // z rdzeniem ESP32 4.x) - obsługuje je podswietlenie.h.
    {
      auto cfg = _touch.config();
      cfg.x_min = 0;  cfg.x_max = 239;
      cfg.y_min = 0;  cfg.y_max = 319;
      cfg.pin_int    = -1;
      cfg.bus_shared = false;
      cfg.spi_host   = -1;          // programowe SPI na własnych pinach (LovyanGFX 1.3.0+)
      cfg.freq       = 1000000;
      cfg.pin_sclk = PIN_T_CLK;
      cfg.pin_mosi = PIN_T_DIN;
      cfg.pin_miso = PIN_T_DO;
      cfg.pin_cs   = PIN_T_CS;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};

// =====================================================================
// Ekran 2 (prawy): 2.8" ILI9341 + dotyk XPT2046 na drugiej szynie SPI (SPI3)
// Piny ekranu 2: P2_... w piny.h
// =====================================================================
class LGFX_Prawy : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel;
  lgfx::Bus_SPI       _bus;
  lgfx::Touch_XPT2046 _touch;

public:
  LGFX_Prawy() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI3_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 27000000;   // przy zakłóceniach obrazu -> 20000000
      cfg.freq_read   = 10000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = P2_SCK;
      cfg.pin_mosi = P2_MOSI;
      cfg.pin_miso = P2_MISO;
      cfg.pin_dc   = P2_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs   = P2_CS;
      cfg.pin_rst  = P2_RST;
      cfg.pin_busy = -1;
      cfg.panel_width  = 240;
      cfg.panel_height = 320;
      cfg.readable   = (P2_MISO >= 0);
      cfg.invert     = false;  // jeśli kolory w negatywie -> true
      cfg.rgb_order  = false;  // jeśli czerwony/niebieski zamienione -> true
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel.config(cfg);
    }
    {
      auto cfg = _touch.config();
      cfg.x_min = 0;  cfg.x_max = 239;
      cfg.y_min = 0;  cfg.y_max = 319;
      cfg.pin_int    = -1;
      cfg.bus_shared = false;
      cfg.spi_host   = -2;          // programowe SPI, OSOBNY slot (-1 ma ekran 1; wspólny slot nadpisywał piny lewego dotyku)
      cfg.freq       = 1000000;
      cfg.pin_sclk = P2_T_CLK;
      cfg.pin_mosi = P2_T_DIN;
      cfg.pin_miso = P2_T_DO;
      cfg.pin_cs   = P2_T_CS;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};
