/*
  CyberdeckCore - Prueba de los 4 botones (UP / DOWN / SELECT / CANCEL)
  --------------------------------------------------------------------
  - UP / DOWN mueven un contador (con auto-repetición si los mantienes).
  - SELECT muestra "SELECT" un instante.
  - CANCEL pone el contador en 0.
  Todo se refleja en la pantalla y en el Monitor Serie (115200).
*/
#include <CyberdeckCore.h>

Cyberdeck deck;

int contador = 0;
const char* ultimo = "-";

void dibujar() {
  deck.clear(TFT_BLACK);
  deck.roundFrame(TFT_DARKGREY);
  deck.title("BOTONES", TFT_CYAN);

  char buf[8];
  itoa(contador, buf, 10);
  deck.centerText(buf, 95, 5, TFT_WHITE);          // contador grande

  deck.centerText("ultimo:", 165, 1, TFT_DARKGREY);
  deck.centerText(ultimo, 180, 2, TFT_GREEN);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n== CyberdeckCore: prueba de botones ==");
  deck.begin();     // inicializa pantalla + botones
  dibujar();
}

void loop() {
  deck.update();    // leer botones (una vez por vuelta)
  bool cambio = false;

  // repeat(): dispara al presionar y se repite si mantienes pulsado
  if (deck.repeat(BTN_UP))   { contador++; ultimo = "UP";   Serial.println("UP");   cambio = true; }
  if (deck.repeat(BTN_DOWN)) { contador--; ultimo = "DOWN"; Serial.println("DOWN"); cambio = true; }

  // pressed(): dispara UNA sola vez por pulsación
  if (deck.pressed(BTN_SELECT)) { ultimo = "SELECT"; Serial.println("SELECT"); cambio = true; }
  if (deck.pressed(BTN_CANCEL)) { contador = 0; ultimo = "CANCEL"; Serial.println("CANCEL"); cambio = true; }

  if (cambio) dibujar();
}
