/*
  ================================================================
  EXAMPLE 5 — DICE (random numbers + a 3-state machine)
  ----------------------------------------------------------------
  The last two ingredients bola8 needs:

  1. RANDOM: esp_random() is the ESP32's HARDWARE random number
     generator (true randomness — no seed needed).
        int roll = esp_random() % 6 + 1;   // 1..6

  2. STATE MACHINE with non-blocking timing:
        IDLE -> (SELECT) -> ROLLING (1 s animation) -> RESULT
     We never use delay() for the animation: we remember WHEN the
     state started (tState = millis()) and compare on every loop.
     That way buttons stay responsive the whole time.

  RESULT shows the number big on screen and lights that many LEDs.
  bola8 has exactly this shape: IDLE -> THINKING -> ANSWER.
  >>> Look for the "CUSTOMIZE:" comments — those are the lines
  >>> you can safely change to make it your own!
  ================================================================
*/
#include <CyberdeckCore.h>

Cyberdeck deck;

enum State { IDLE, ROLLING, RESULT };
State    state  = IDLE;
uint32_t tState = 0;         // millis() when the state started
int      roll   = 1;         // dice result 1..6

void goTo(State s);          // declared below

void drawIdle() {
  deck.clear(0x3008);
  deck.centerText("DICE", 70, 3, 0xC97F);
  deck.centerText("SELECT: roll", 140, 1, 0x9BB5);
  deck.ledOff();
}

void drawRolling() {
  deck.clear(0x3008);
  deck.centerText("rolling...", 105, 2, TFT_WHITE);
}

// While ROLLING: show fast-changing numbers (pure suspense,
// the real result was already picked in goTo).
void animateRolling() {
  static uint32_t tFlick = 0;
  if (millis() - tFlick < 100) return;      // every 100 ms
  tFlick = millis();
  deck.gfx.fillRect(95, 130, 50, 30, 0x3008);   // erase old number
  deck.centerText(String(esp_random() % 6 + 1).c_str(), 135, 3, 0x9BB5);
}

void drawResult() {
  deck.clear(TFT_BLACK);
  deck.centerText("you rolled", 65, 1, TFT_WHITE);
  deck.centerText(String(roll).c_str(), 95, 5, 0xC97F);
  deck.centerText("SELECT: again", 200, 1, 0x9BB5);
  // light as many LEDs as the roll (green)
  deck.ledOff();
  for (int i = 0; i < roll; i++) deck.leds[i] = CRGB(40, 220, 80);  // CUSTOMIZE: LED color
  deck.showLeds();
}

void goTo(State s) {
  state  = s;
  tState = millis();                        // remember when we entered
  switch (s) {
    case IDLE:    drawIdle();    break;
    case ROLLING: roll = esp_random() % 6 + 1;   // CUSTOMIZE: % 6 = a 6-sided die
                                                 // (up to % 10 — only 10 LEDs!)
                  drawRolling(); break;
    case RESULT:  drawResult();  break;
  }
}

void setup() {
  deck.begin();
  deck.setLedBrightness(50);
  goTo(IDLE);
}

void loop() {
  deck.update();

  switch (state) {
    case IDLE:
      if (deck.pressed(BTN_SELECT)) goTo(ROLLING);
      break;

    case ROLLING:
      animateRolling();
      if (millis() - tState > 1000) goTo(RESULT);   // CUSTOMIZE: 1000 = ms of suspense
      break;

    case RESULT:
      if (deck.pressed(BTN_SELECT)) goTo(ROLLING);  // roll again
      if (deck.pressed(BTN_CANCEL)) goTo(IDLE);
      break;
  }
}
