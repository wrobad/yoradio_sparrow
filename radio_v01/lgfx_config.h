// Konfiguracja wyświetlaczy (LovyanGFX)
// Dwa ekrany Waveshare 19804 (Pico-ResTouch-LCD-2.8): IPS 240x320 ST7789 + dotyk XPT2046.
// Obraz i dotyk każdego ekranu dzielą jedną sprzętową szynę SPI (lewy SPI2, prawy SPI3).
// Piny: piny.h. Podświetlenie obsługuje podswietlenie.h (nie LovyanGFX).
//
// Jeśli po wgraniu:
//   kolory w negatywie                  -> zmień EKRAN_INVERT na false
//   czerwony z niebieskim zamienione    -> zmień EKRAN_RGB_ORDER na true
//   obraz do góry nogami                -> ROTACJA_EKRANU1/2 w piny.h (1 albo 3)
//   zakłócenia obrazu                   -> EKRAN_FREQ na 20000000
#pragma once
#include <LovyanGFX.hpp>
#include "piny.h"

#define EKRAN_INVERT     true       // ST7789 IPS zwykle wymaga odwrócenia kolorów
#define EKRAN_RGB_ORDER  false
#define EKRAN_FREQ       27000000   // zapis do ekranu [Hz] (piny przez matrycę GPIO)
#define DOTYK_FREQ       2500000    // XPT2046 [Hz]

template <int HOST, int SCK, int MOSI, int MISO, int DC, int CS, int RST, int TCS>
class LGFX_Waveshare : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789  _panel;
  lgfx::Bus_SPI       _bus;
  lgfx::Touch_XPT2046 _touch;

public:
  LGFX_Waveshare() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = (spi_host_device_t)HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = EKRAN_FREQ;
      cfg.freq_read   = 10000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = SCK;
      cfg.pin_mosi = MOSI;
      cfg.pin_miso = MISO;
      cfg.pin_dc   = DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs   = CS;
      cfg.pin_rst  = RST;
      cfg.pin_busy = -1;
      cfg.panel_width   = 240;
      cfg.panel_height  = 320;
      cfg.offset_x      = 0;
      cfg.offset_y      = 0;
      cfg.readable      = true;
      cfg.invert        = EKRAN_INVERT;
      cfg.rgb_order     = EKRAN_RGB_ORDER;
      cfg.dlen_16bit    = false;
      cfg.bus_shared    = true;      // na tej szynie jest też dotyk
      _panel.config(cfg);
    }
    {
      auto cfg = _touch.config();
      cfg.x_min = 0;  cfg.x_max = 239;
      cfg.y_min = 0;  cfg.y_max = 319;
      cfg.pin_int    = -1;           // TP_IRQ niepodłączone
      cfg.bus_shared = true;         // ta sama szyna co obraz
      cfg.offset_rotation = 0;
      cfg.spi_host   = (spi_host_device_t)HOST;
      cfg.freq       = DOTYK_FREQ;
      cfg.pin_sclk = SCK;
      cfg.pin_mosi = MOSI;
      cfg.pin_miso = MISO;
      cfg.pin_cs   = TCS;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};

// Lewy ekran (sterowanie) i prawy ekran (wyświetlacz)
using LGFX       = LGFX_Waveshare<SPI2_HOST, PIN_SCK, PIN_MOSI, PIN_MISO, PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_RST, PIN_T_CS>;
using LGFX_Prawy = LGFX_Waveshare<SPI3_HOST, P2_SCK, P2_MOSI, P2_MISO, P2_DC, P2_CS, P2_RST, P2_T_CS>;
