/*
  bola8 — Magic 8-Ball / Oracle
  --------------------------------------------------------------
  State machine: IDLE (menu) → THINKING (~1.5s) → ANSWER.
  - IDLE     : UP/DOWN pick a mode, SELECT asks.
  - THINKING : the little brain animates while the oracle thinks.
  - ANSWER   : SELECT = another answer, CANCEL = back to the menu.

  Code and comments are in English; everything shown ON THE DISPLAY
  stays in Spanish (modes, answers, hints).

  Board: ESP32 Dev Module · core 3.x · Huge APP partition · 115200

  ----------------------------------------------------------------
  HOW TO CUSTOMIZE — make this oracle YOURS. Look for the
  "CUSTOMIZE:" comments in the code. Quick map:

   1. The 4 modes ....... MODES[] below (short names!) and their
                          ring color in MODE_HUE[].
   2. The answers ....... answers.h (~20 per mode; short, ASCII).
   3. Theme colors ...... BG_COLOR (background) and COL_ANSWER
                          (text). RGB565: make your own with
                          deck.gfx.color565(r, g, b) — see example 3.
   4. Thinking time ..... THINKING_MS (suspense before the answer).
   5. LED effects ....... leds.h (fxSplash/fxIdle/fxThinking/fxAnswer).
   6. Boot animation .... splash_frames.h (export frames from Lopaka,
                          https://lopaka.app) + timing in splash.h.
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

// CUSTOMIZE: ring color (HSV hue, 0..65535) for each mode, in MODES[] order.
// Examples: 0=red 10000=orange 22000=green 40000=blue 52000=purple 58000=pink
const uint16_t MODE_HUE[] = { 58000, 46000, 63000, 52000 };

// ================================================================
//  1) DATA
// ================================================================
// CUSTOMIZE: your 4 modes! Keep the names short so they fit the menu.
// The answers for each one live in answers.h (same order).
const char* MODES[]   = { "Amor", "Destino", "Advertencia", "Si/No" };
const int   MODES_Y[] = { 73, 102, 130, 158 };   // Y from the Lopaka export
CDMenu menu;

// CUSTOMIZE: theme colors (RGB565 — build your own with deck.gfx.color565)
const uint16_t BG_COLOR   = 0x3008;  // deep violet background
const uint16_t COL_ANSWER = 0xC97F;  // answer + "Pensando" text (pink)

// CUSTOMIZE: how long the oracle "thinks" before answering (ms)
const uint32_t THINKING_MS = 1500;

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
  tft.fillScreen(BG_COLOR);
  // title (size 2, fixed: if we don't set it, it inherits the previous
  // screen's size and comes out sometimes small, sometimes big)
  tft.setTextColor(COL_ANSWER);   // "Elige" in the Love color
  tft.setFreeFont(&Petme8x8);
  tft.setTextSize(2);
  tft.drawString("Elige", 45, 44);
  tft.setFreeFont(NULL);
  tft.setTextSize(1);
  // button icons + hints
  tft.drawBitmap(47, 198, image_ButtonUp_bits,        7, 4, 0x9BB5);
  tft.drawBitmap(47, 203, image_ButtonUp_copy_1_bits, 7, 4, 0x9BB5);
  tft.drawBitmap(125, 198, image_ButtonCenter_bits,   7, 7, 0x9BB5);
  tft.setTextColor(0x9BB5);
  tft.drawString("Mover", 58, 199);
  tft.drawString("Seleccionar", 135, 198);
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
//  4) DRAWING — THINKING (the little brain loops while the oracle thinks)
// ================================================================
uint32_t tFrame   = 0;
uint8_t  frameIdx = 0;

void drawThinkingFrame() {
  // clear the area and draw the frame letting the black show as violet
  tft.fillRect(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H, BG_COLOR);
  tft.pushImage(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H,
                SPLASH_FRAMES[frameIdx], (uint16_t)0x0000);
}

void drawThinking() {
  tft.fillScreen(BG_COLOR);
  frameIdx = 0;
  tFrame   = millis();
  drawThinkingFrame();
  tft.setFreeFont(NULL);
  tft.setTextSize(1);
  tft.setTextColor(COL_ANSWER);
  printCentered("Pensando...", 205);
}

void animateThinking() {
  if (millis() - tFrame < 125) return;      // ~8 fps, like the splash
  tFrame   = millis();
  frameIdx = (frameIdx + 1) % SPLASH_N_FRAMES;
  drawThinkingFrame();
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
  tft.fillScreen(BG_COLOR);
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
  printCentered("SELECT: otra   CANCEL: volver", 195);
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
      if (millis() - tState > THINKING_MS) goTo(ANSWER);
      break;

    case ANSWER:
      if (deck.pressed(BTN_SELECT)) { pickAnswer(); goTo(THINKING); }
      if (deck.pressed(BTN_CANCEL)) goTo(IDLE);
      break;
  }
}
