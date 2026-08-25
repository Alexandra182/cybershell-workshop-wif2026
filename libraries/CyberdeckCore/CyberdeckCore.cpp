/*
  ======================================================================
  CyberdeckCore - implementación
  ======================================================================
*/
#include "CyberdeckCore.h"

// ----------------------------------------------------------------------
// CICLO DE VIDA
// ----------------------------------------------------------------------
void Cyberdeck::begin(uint8_t brillo) {
  // Pantalla
  gfx.init();
  gfx.setBrightness(brillo);
  gfx.fillScreen(TFT_BLACK);

  // Botones (pull-up interno: LOW = presionado)
  _initBoton(BTN_UP,     PIN_BTN_UP);
  _initBoton(BTN_DOWN,   PIN_BTN_DOWN);
  _initBoton(BTN_SELECT, PIN_BTN_SELECT);
  _initBoton(BTN_CANCEL, PIN_BTN_CANCEL);

  // NeoPixels: FastLED es el único driver que los toca (ver nota en el .h).
  // El sketch NO debe llamar FastLED.addLeds() de nuevo: ya queda registrado
  // aquí y puede escribir directo en deck.leds[] + deck.showLeds().
  FastLED.addLeds<WS2812B, PIN_NEOPIXEL, GRB>(leds, CD_NUM_PIXELS);
  FastLED.setBrightness(90);
  ledOff();
}

void Cyberdeck::_initBoton(Boton b, uint8_t pin) {
  EstadoBoton &e = _btn[b];
  // Los GPIO 34-39 del ESP32 son SOLO-ENTRADA y NO tienen pull-up interno:
  // ahí hace falta un pull-up EXTERNO en la PCB. Para el resto, usamos el
  // pull-up interno. En ambos casos: botón a GND, LOW = presionado.
  if (pin >= 34 && pin <= 39) pinMode(pin, INPUT);
  else                        pinMode(pin, INPUT_PULLUP);
  e.pin              = pin;
  e.nivelEstable     = HIGH;   // suelto al arrancar (evita falso disparo)
  e.ultimaLectura    = HIGH;
  e.tCambio          = 0;
  e.tRepeticion      = 0;
  e.flancoBajada     = false;
  e.flancoSubida     = false;
  e.eventoRepeticion = false;
}

// ----------------------------------------------------------------------
// LECTURA DE BOTONES (antirrebote + flancos + auto-repetición)
// ----------------------------------------------------------------------
void Cyberdeck::update() {
  for (int i = 0; i < BTN_COUNT; i++) {
    _updateBoton(_btn[i]);
  }
}

void Cyberdeck::_updateBoton(EstadoBoton &e) {
  const unsigned long ahora = millis();

  // Los eventos duran solo una vuelta de loop: se limpian al inicio.
  e.flancoBajada     = false;
  e.flancoSubida     = false;
  e.eventoRepeticion = false;

  bool lectura = digitalRead(e.pin);

  // Reinicia el temporizador de rebote si la lectura cruda cambió
  if (lectura != e.ultimaLectura) {
    e.tCambio = ahora;
    e.ultimaLectura = lectura;
  }

  // ¿La lectura lleva estable más que el tiempo de antirrebote?
  if ((ahora - e.tCambio) > CD_DEBOUNCE_MS && lectura != e.nivelEstable) {
    e.nivelEstable = lectura;
    if (e.nivelEstable == LOW) {           // flanco de bajada = recién presionado
      e.flancoBajada     = true;
      e.eventoRepeticion = true;           // el primer "tick" es inmediato
      e.tRepeticion      = ahora + CD_REPEAT_DELAY_MS;
    } else {                                // flanco de subida = recién soltado
      e.flancoSubida = true;
    }
  }

  // Auto-repetición mientras se mantiene presionado
  if (e.nivelEstable == LOW && (long)(ahora - e.tRepeticion) >= 0) {
    e.eventoRepeticion = true;
    e.tRepeticion = ahora + CD_REPEAT_INTERVAL_MS;
  }
}

// ----------------------------------------------------------------------
// CONSULTAS DE ENTRADA
// ----------------------------------------------------------------------
bool Cyberdeck::pressed(Boton b) const  { return _btn[b].flancoBajada; }
bool Cyberdeck::released(Boton b) const { return _btn[b].flancoSubida; }
bool Cyberdeck::held(Boton b) const     { return _btn[b].nivelEstable == LOW; }
bool Cyberdeck::repeat(Boton b) const   { return _btn[b].eventoRepeticion; }

// ----------------------------------------------------------------------
// PANTALLA / ENERGÍA
// ----------------------------------------------------------------------
void Cyberdeck::setBrightness(uint8_t v) { gfx.setBrightness(v); }

// ----------------------------------------------------------------------
// NEOPIXELS (tira WS2812B GRB, manejada SOLO con FastLED)
// Prohibido neopixelWrite() aquí: su driver RMT choca con el de FastLED
// y el ESP32 aborta con "rmt(legacy): CONFLICT!".
// ----------------------------------------------------------------------
void Cyberdeck::led(uint8_t r, uint8_t g, uint8_t b) {
  fill_solid(leds, CD_NUM_PIXELS, CRGB(r, g, b));
  FastLED.show();
}

void Cyberdeck::led(uint16_t color565) {
  // Expande RGB565 -> RGB888 (0-255 por canal)
  uint8_t r = ((color565 >> 11) & 0x1F) * 255 / 31;
  uint8_t g = ((color565 >> 5)  & 0x3F) * 255 / 63;
  uint8_t b = ( color565        & 0x1F) * 255 / 31;
  led(r, g, b);
}

void Cyberdeck::ledOff() {
  fill_solid(leds, CD_NUM_PIXELS, CRGB::Black);
  FastLED.show();
}

void Cyberdeck::showLeds() {
  FastLED.show();
}

void Cyberdeck::setLedBrightness(uint8_t v) {
  FastLED.setBrightness(v);
}

// ----------------------------------------------------------------------
// HELPERS DE UI (pensados para el círculo de 240x240)
// ----------------------------------------------------------------------
void Cyberdeck::clear(uint16_t color) {
  gfx.fillScreen(color);
}

void Cyberdeck::centerText(const char* txt, int y, uint8_t size, uint16_t color) {
  gfx.setTextColor(color);
  gfx.setTextSize(size);
  gfx.setTextDatum(textdatum_t::top_center);   // centra alrededor de x=120
  gfx.drawString(txt, CD_CENTER_X, y);
}

void Cyberdeck::title(const char* txt, uint16_t color) {
  // Zona segura de arriba dentro del círculo
  centerText(txt, 28, 2, color);
}

void Cyberdeck::roundFrame(uint16_t color) {
  // Anillo un par de píxeles adentro del borde para que no lo corte el bisel
  gfx.drawCircle(CD_CENTER_X, CD_CENTER_Y, CD_RADIUS - 2, color);
}
