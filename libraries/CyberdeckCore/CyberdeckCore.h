/*
  ======================================================================
  CyberdeckCore - Núcleo compartido de las cyberdecks
  ----------------------------------------------------------------------
  Placa    : ESP32 DevKit (WROOM-32)
  Pantalla : GC9A01 redonda 240x240 (SPI, LovyanGFX)
  Botones  : UP, DOWN, SELECT, CANCEL (a GND, INPUT_PULLUP)

  Este núcleo es la base para programar la cyberdeck.

      #include <CyberdeckCore.h>
      Cyberdeck deck;

      void setup() { deck.begin(); ... }
      void loop()  {
        deck.update();
        if (deck.pressed(BTN_SELECT)) { ... }
      }

  
  ======================================================================
*/
#ifndef CYBERDECK_CORE_H
#define CYBERDECK_CORE_H

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// ----------------------------------------------------------------------
// PINES POR DEFECTO (se pueden sobreescribir antes del #include)
// ----------------------------------------------------------------------
#ifndef PIN_TFT_SCK
  #define PIN_TFT_SCK   18
#endif
#ifndef PIN_TFT_MOSI
  #define PIN_TFT_MOSI  23
#endif
#ifndef PIN_TFT_MISO
  #define PIN_TFT_MISO  -1     // GC9A01 no usa MISO
#endif
#ifndef PIN_TFT_CS
  #define PIN_TFT_CS     5
#endif
#ifndef PIN_TFT_DC
  #define PIN_TFT_DC     2
#endif
#ifndef PIN_TFT_RST
  #define PIN_TFT_RST    4
#endif
#ifndef PIN_TFT_BL
  #define PIN_TFT_BL    15     // backlight; pon -1 si tu módulo no lo trae
#endif

#ifndef PIN_BTN_UP
  #define PIN_BTN_UP     32
#endif
#ifndef PIN_BTN_DOWN
  #define PIN_BTN_DOWN   33
#endif
#ifndef PIN_BTN_SELECT
  #define PIN_BTN_SELECT 25
#endif
#ifndef PIN_BTN_CANCEL
  #define PIN_BTN_CANCEL 26
#endif

// ----------------------------------------------------------------------
// GEOMETRÍA DE LA PANTALLA REDONDA (para dibujar dentro del círculo)
// ----------------------------------------------------------------------
static const int CD_W        = 240;
static const int CD_H        = 240;
static const int CD_CENTER_X = 120;
static const int CD_CENTER_Y = 120;
static const int CD_RADIUS   = 120;

// ----------------------------------------------------------------------
// BOTONES: índice de cada uno. BTN_COUNT = cuántos hay.
// ----------------------------------------------------------------------
// Nota: van con prefijo BTN_ porque el core del ESP32 ya define un enum
// STATUS con un valor CANCEL (colisionaría si usáramos nombres sueltos).
enum Boton : uint8_t {
  BTN_UP = 0,
  BTN_DOWN,
  BTN_SELECT,
  BTN_CANCEL,
  BTN_COUNT
};

// Tiempos de antirrebote y auto-repetición (ms)
#ifndef CD_DEBOUNCE_MS
  #define CD_DEBOUNCE_MS       30
#endif
#ifndef CD_REPEAT_DELAY_MS
  #define CD_REPEAT_DELAY_MS   400   // espera antes de empezar a repetir
#endif
#ifndef CD_REPEAT_INTERVAL_MS
  #define CD_REPEAT_INTERVAL_MS 120  // cada cuánto repite mientras se mantiene
#endif

// ----------------------------------------------------------------------
// CLASE DE LA PANTALLA (LovyanGFX / GC9A01)
// ----------------------------------------------------------------------
class CyberdeckLGFX : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 _panel;
  lgfx::Bus_SPI      _bus;
  lgfx::Light_PWM    _light;

public:
  CyberdeckLGFX(void) {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI3_HOST;   // VSPI (usa VSPI_HOST si SPI3_HOST diera error)
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = true;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_TFT_SCK;
      cfg.pin_mosi    = PIN_TFT_MOSI;
      cfg.pin_miso    = PIN_TFT_MISO;
      cfg.pin_dc      = PIN_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs           = PIN_TFT_CS;
      cfg.pin_rst          = PIN_TFT_RST;
      cfg.pin_busy         = -1;
      cfg.panel_width      = CD_W;
      cfg.panel_height     = CD_H;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.offset_rotation  = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = false;
      cfg.invert           = true;   // IPS: colores correctos
      cfg.rgb_order        = false;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = true;   // comparte SPI con la SD (a futuro)
      _panel.config(cfg);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl      = PIN_TFT_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 7;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
    setPanel(&_panel);
  }
};

// ----------------------------------------------------------------------
// ESTADO INTERNO DE CADA BOTÓN
// ----------------------------------------------------------------------
struct EstadoBoton {
  uint8_t       pin;
  bool          nivelEstable;   // HIGH = suelto, LOW = presionado
  bool          ultimaLectura;
  unsigned long tCambio;        // para antirrebote
  unsigned long tRepeticion;    // para auto-repetición
  bool          flancoBajada;   // recién presionado (evento, 1 vuelta)
  bool          flancoSubida;   // recién soltado (evento, 1 vuelta)
  bool          eventoRepeticion; // "tick" de auto-repetición
};

// ----------------------------------------------------------------------
// CLASE PRINCIPAL: agrupa pantalla + botones + helpers de UI
// ----------------------------------------------------------------------
class Cyberdeck {
public:
  CyberdeckLGFX gfx;   // acceso directo a la pantalla: deck.gfx.fillScreen(...)

  // ---- ciclo de vida ----
  void begin(uint8_t brillo = 255);  // inicializa pantalla + botones
  void update();                     // LEER botones: llamar 1 vez por loop()

  // ---- entrada (usar dentro de loop, tras update) ----
  bool pressed (Boton b) const;  // true UNA vez al presionar (flanco)
  bool released(Boton b) const;  // true UNA vez al soltar (flanco)
  bool held    (Boton b) const;  // true mientras se mantenga presionado (nivel)
  bool repeat  (Boton b) const;  // true al presionar y luego repetido si se mantiene
                                 // (ideal para UP/DOWN: mover/contar rápido)

  // ---- pantalla / energía ----
  void setBrightness(uint8_t v); // 0..255 (para atenuar y ahorrar batería)

  // ---- helpers de UI pensados para el círculo de 240x240 ----
  void clear(uint16_t color = TFT_BLACK);
  // Texto centrado horizontalmente (x=120). 'y' es la parte superior del texto.
  void centerText(const char* txt, int y, uint8_t size = 2,
                  uint16_t color = TFT_WHITE);
  // Título grande centrado en la zona segura de arriba.
  void title(const char* txt, uint16_t color = TFT_CYAN);
  // Marco circular decorativo (borde interior del área segura).
  void roundFrame(uint16_t color = TFT_DARKGREY);

private:
  EstadoBoton _btn[BTN_COUNT];
  void _initBoton(Boton b, uint8_t pin);
  void _updateBoton(EstadoBoton &e);
};

// Menú de lista genérico (se apoya en la clase Cyberdeck de arriba).
#include "CyberdeckMenu.h"

#endif // CYBERDECK_CORE_H
