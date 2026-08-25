/*
  ================================================================
  EXAMPLE 2 — BUTTONS + UART (Serial Monitor at 115200)
  ----------------------------------------------------------------
  Board buttons: UP (GPIO36), DOWN (39), SELECT/ENTER (34),
  CANCEL (35). CyberdeckCore reads them for you:

    deck.update();            // call ONCE per loop()!
    deck.pressed(BTN_UP);     // true ONCE when pressed (edge)
    deck.released(BTN_UP);    // true ONCE when released
    deck.held(BTN_UP);        // true while held down

  UART: Serial.begin(115200) + Serial.println(). Open the IDE's
  Serial Monitor (115200 baud) to see the messages.
  EXTRA: type a letter in the monitor and the board reacts
  (r/g/b/x change the LEDs) — communication in BOTH directions.

  Each button: serial message + name on screen + LED ring color
    UP = blue, DOWN = green, SELECT = pink, CANCEL = off
  >>> Look for the "CUSTOMIZE:" comments — those are the lines
  >>> you can safely change to make it your own!
  ================================================================
*/
#include <CyberdeckCore.h>

Cyberdeck deck;

const char* NAMES[BTN_COUNT] = { "UP", "DOWN", "SELECT", "CANCEL" };

void showButton(const char* name) {
  deck.clear(0x3008);
  deck.centerText("BUTTONS + UART", 60, 2, 0xC97F);
  deck.centerText("last button:", 105, 1, 0x9BB5);
  deck.centerText(name, 130, 2, 0xBC9F);
}

void setup() {
  Serial.begin(115200);
  deck.begin();                 // display + buttons + NeoPixels
  deck.setLedBrightness(50);
  showButton("(none)");
  Serial.println();
  Serial.println("=== CyberShell: button test ===");
  Serial.println("Press a button, or type r/g/b/x here.");
}

void loop() {
  deck.update();                // reads the 4 buttons (once per loop)

  // --- buttons -> serial + display + LEDs ---
  for (int b = 0; b < BTN_COUNT; b++) {
    if (deck.pressed((Boton)b)) {
      Serial.printf("PRESSED:  %s\n", NAMES[b]);
      showButton(NAMES[b]);
      switch (b) {
        // CUSTOMIZE: pick your own (r, g, b) color for each button!
        case BTN_UP:     deck.led(0, 80, 255);   break;  // blue
        case BTN_DOWN:   deck.led(0, 255, 60);   break;  // green
        case BTN_SELECT: deck.led(255, 40, 120); break;  // pink
        case BTN_CANCEL: deck.ledOff();          break;
      }
    }
    if (deck.released((Boton)b))
      Serial.printf("RELEASED: %s\n", NAMES[b]);
  }

  // --- serial -> board: r=red g=green b=blue x=off ---
  // CUSTOMIZE: add your own letters! e.g. case 'p': deck.led(255,0,255); ...
  if (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'r': deck.led(255, 0, 0); Serial.println("LEDs: RED");   break;
      case 'g': deck.led(0, 255, 0); Serial.println("LEDs: GREEN"); break;
      case 'b': deck.led(0, 0, 255); Serial.println("LEDs: BLUE");  break;
      case 'x': deck.ledOff();       Serial.println("LEDs: off");   break;
    }
  }
}
