/*
  bola8 — Magic 8-Ball / Oracle
  --------------------------------------------------------------
  State machine: IDLE (menu) → THINKING (~1.5s) → ANSWER.
  - IDLE     : UP/DOWN pick a mode, SELECT asks.
  - THINKING : waits ~1.5s (simple animation for now).
  - ANSWER   : SELECT = another answer, CANCEL = back to the menu.

  Board: ESP32 Dev Module · core 3.x · Huge APP partition · 115200
*/

#include <CyberdeckCore.h>
#include "Petme8x8.h"
#include "answers.h"

// The brain frames come with a black background: we make it transparent so
// the violet shows through. (If you bake the violet background in Lopaka and
// re-export, delete this line and the splash becomes opaque = lighter.)
#define SPLASH_TRANSPARENT 0x0000
#include "splash.h"

#include "leds.h"       // ring of 10 NeoPixels on GPIO 25

Cyberdeck deck;
auto& tft = deck.gfx;  // the Lopaka export uses "tft"

SplashAnim splash;     // boot animation (little brain)
Leds       leds;       // NeoPixel ring

// Ring color (HSV, 0..65535) for each mode, in MODES[] order:
//   Love, Destiny, Warning, Yes/No
const uint16_t MODE_HUE[] = { 58000, 46000, 63000, 52000 };

// ================================================================
//  1) DATA
// ================================================================
const char* MODES[]   = { "Love", "Destiny", "Warning", "Yes/No" };
const int   MODES_Y[] = { 73, 102, 130, 158 };   // Y from the Lopaka export
CDMenu menu;

// Color of the answer text and of "Thinking" (the one you liked, from Love)
const uint16_t COL_ANSWER = 0xC97F;

// Button icons (Lopaka bitmaps)
static const unsigned char PROGMEM image_ButtonCenter_bits[]    = { 0x38, 0x44, 0xba, 0xba, 0xba, 0x44, 0x38 };
static const unsigned char PROGMEM image_ButtonUp_bits[]        = { 0x10, 0x38, 0x7c, 0xfe };
static const unsigned char PROGMEM image_ButtonUp_copy_1_bits[] = { 0xfe, 0x7c, 0x38, 0x10 };

// ================================================================
//  2) STATES
// ================================================================
enum State { SPLASH, IDLE, THINKING, ANSWER };
State    state       = SPLASH;
uint32_t tState      = 0;     // millis when the state was entered
uint8_t  currentMode = 0;     // chosen mode (0..3)
int      answerIdx   = 0;     // index of the chosen answer

// ================================================================
//  3) DRAWING — IDLE (Lopaka chrome + menu)
// ================================================================
void drawChrome() {
  tft.fillScreen(0x3008);
  // title (size 2, fixed: if we don't set it, it inherits the previous
  // screen's size and comes out sometimes small, sometimes big)
  tft.setTextColor(COL_ANSWER);   // "Choose" in the Love color
  tft.setFreeFont(&Petme8x8);
  tft.setTextSize(2);
  tft.drawString("Choose", 45, 44);
  tft.setFreeFont(NULL);
  tft.setTextSize(1);
  // button icons + hints
  tft.drawBitmap(47, 198, image_ButtonUp_bits,        7, 4, 0x9BB5);
  tft.drawBitmap(47, 203, image_ButtonUp_copy_1_bits, 7, 4, 0x9BB5);
  tft.drawBitmap(125, 198, image_ButtonCenter_bits,   7, 7, 0x9BB5);
  tft.setTextColor(0x9BB5);
  tft.drawString("Move", 58, 199);
  tft.drawString("Select", 135, 198);
}

void drawIdle() {
  drawChrome();
  menu.draw(deck);
}

// Draws text centered at x=120 on row 'y' (top edge)
void printCentered(const char* txt, int y) {
  int w = tft.textWidth(txt);
  tft.setCursor(120 - w / 2, y);
  tft.print(txt);
}

// ================================================================
//  4) DRAWING — THINKING (placeholder; the real animation comes later)
// ================================================================
void drawThinking() {
  tft.fillScreen(0x3008);
  tft.setFreeFont(NULL);
  tft.setTextSize(2);
  tft.setTextColor(COL_ANSWER);
  printCentered("Thinking", 100);
}

uint32_t tDots = 0;
uint8_t  nDots = 0;
void animateThinking() {
  if (millis() - tDots < 300) return;
  tDots = millis();
  nDots = (nDots + 1) % 4;
  tft.fillRect(95, 128, 50, 22, 0x3008);   // clear the dots area
  tft.setTextSize(2);
  tft.setTextColor(COL_ANSWER);
  String d = "";
  for (uint8_t i = 0; i < nDots; i++) d += ".";
  printCentered(d.c_str(), 128);
}

// ================================================================
//  5) DRAWING — ANSWER (word-wrapped text + mode tint)
// ================================================================
// Splits 'txt' into lines of <= MAXC characters and draws them centered.
void drawWrapped(const char* txt, uint16_t color) {
  const int MAXC = 14;
  char buf[64];
  strncpy(buf, txt, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = 0;

  String lines[4];
  uint8_t n = 0;
  String cur = "";
  char* tok = strtok(buf, " ");
  while (tok && n < 4) {
    String w = tok;
    if (cur.length() == 0)                              cur = w;
    else if (cur.length() + 1 + w.length() <= (unsigned)MAXC) cur += " " + w;
    else { lines[n++] = cur; cur = w; }
    tok = strtok(NULL, " ");
  }
  if (cur.length() && n < 4) lines[n++] = cur;

  tft.setFreeFont(NULL);
  tft.setTextSize(2);
  tft.setTextColor(color);
  const int lh = 24;                       // line height
  int y0 = 120 - (n * lh) / 2;             // vertical centering of the block
  for (uint8_t i = 0; i < n; i++) printCentered(lines[i].c_str(), y0 + i * lh);
}

void drawAnswer() {
  tft.fillScreen(0x3008);
  // mode name on top (white)
  tft.setFreeFont(NULL);
  tft.setTextSize(2);
  tft.setTextColor(0xFFFF);
  printCentered(MODES[currentMode], 38);
  // the answer, centered, tinted by mode
  drawWrapped(ANSWERS[currentMode][answerIdx], COL_ANSWER);
  // hint
  tft.setTextSize(1);
  tft.setTextColor(0x9BB5);
  printCentered("SELECT: again   CANCEL: back", 195);
}

// ================================================================
//  6) TRANSITIONS
// ================================================================
void drawState() {
  switch (state) {
    case SPLASH:   splash.begin(deck); break;
    case IDLE:     drawIdle();     break;
    case THINKING: drawThinking(); break;
    case ANSWER:   drawAnswer();   break;
  }
}

void goTo(State s) {
  state  = s;
  tState = millis();

  // LED pattern for each state
  switch (s) {
    case SPLASH:   leds.setMode(LED_SPLASH);   break;
    case IDLE:     leds.setMode(LED_IDLE);     break;
    case THINKING: leds.setMode(LED_THINKING); break;
    case ANSWER:   leds.answerHue(MODE_HUE[currentMode]);
                   leds.setMode(LED_ANSWER);   break;
  }

  drawState();
}

void pickAnswer() {
  currentMode = menu.sel;                        // the mode highlighted in the menu
  answerIdx   = esp_random() % N_ANSWERS[currentMode];  // random answer (HW RNG)
}

// ================================================================
//  7) SETUP / LOOP
// ================================================================
void setup() {
  deck.begin();
  leds.begin();

  menu.items = MODES;
  menu.count = 4;
  menu.itemY = MODES_Y;
  menu.itemX = 56;
  menu.box(35, 164, 19, COL_ANSWER);   // selection box in the Love color
  menu.colors(0xFFFF, 0xFFFF);         // white letters

  goTo(SPLASH);   // start with the little-brain animation
}

void loop() {
  deck.update();
  leds.update();

  switch (state) {
    case SPLASH:
      if (splash.update(deck)) goTo(IDLE);            // finished -> menu
      // any button skips the splash
      if (deck.pressed(BTN_SELECT) || deck.pressed(BTN_CANCEL) ||
          deck.pressed(BTN_UP)     || deck.pressed(BTN_DOWN)) goTo(IDLE);
      break;

    case IDLE:
      if (menu.navigate(deck)) drawIdle();
      if (deck.pressed(BTN_SELECT)) { pickAnswer(); goTo(THINKING); }
      break;

    case THINKING:
      animateThinking();
      if (millis() - tState > 1500) goTo(ANSWER);
      break;

    case ANSWER:
      if (deck.pressed(BTN_SELECT)) { pickAnswer(); goTo(THINKING); }
      if (deck.pressed(BTN_CANCEL)) goTo(IDLE);
      break;
  }
}
