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
}

void Cyberdeck::_initBoton(Boton b, uint8_t pin) {
  EstadoBoton &e = _btn[b];
  pinMode(pin, INPUT_PULLUP);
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
