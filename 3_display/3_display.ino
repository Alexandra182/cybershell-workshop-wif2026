/*
  ================================================================
  EXAMPLE 3 — DISPLAY (round 240x240 screen, GC9A01)
  ----------------------------------------------------------------
  The display is driven by CyberdeckCore + LovyanGFX. Two levels:

  Easy helpers (from CyberdeckCore):
    deck.clear(color);                    // fill the whole screen
    deck.centerText(txt, y, size, color); // centered text at row y

  Full graphics (LovyanGFX, via deck.gfx):
    deck.gfx.fillCircle(x, y, r, color);
    deck.gfx.drawCircle(x, y, r, color);
    deck.gfx.fillRect(x, y, w, h, color);
    deck.gfx.drawLine(x0, y0, x1, y1, color);
    deck.gfx.setCursor(x, y); deck.gfx.print("free text");

  COLORS are RGB565: 16 bits = 5 red + 6 green + 5 blue.
    deck.gfx.color565(r, g, b)  converts from 0..255 RGB.
    Handy ones: 0x3008 violet bg · 0xC97F pink · 0x9BB5 gray-blue
                TFT_WHITE, TFT_RED, TFT_GREEN, TFT_BLUE, TFT_BLACK

  The screen is ROUND: the corners of the 240x240 square are cut
  off, so keep important content near the center (60..180).

  Press SELECT to move through the 4 demo pages.
  >>> Look for the "CUSTOMIZE:" comments — those are the lines
  >>> you can safely change to make it your own!
  ================================================================
*/
#include <CyberdeckCore.h>

Cyberdeck deck;

const int N_PAGES = 4;

void drawPage(int p) {
  switch (p) {
    case 0:   // helpers: clear + centered text
      deck.clear(0x3008);                          // violet background
      deck.centerText("DISPLAY", 60, 2, 0xC97F);   // size 2, pink
      deck.centerText("centered text", 105, 1, TFT_WHITE);
      deck.centerText("size 1, gray-blue", 125, 1, 0x9BB5);   // CUSTOMIZE: try your text here
      deck.centerText("BIG", 150, 3, TFT_GREEN);   // size 3
      break;

    case 1: { // your own colors with color565
      deck.clear(TFT_BLACK);
      deck.centerText("color565(r,g,b)", 55, 1, TFT_WHITE);
      // CUSTOMIZE: invent your own colors — change the (r, g, b) values
      uint16_t orange = deck.gfx.color565(255, 140, 0);
      uint16_t teal   = deck.gfx.color565(0, 180, 170);
      uint16_t purple = deck.gfx.color565(160, 60, 255);
      deck.gfx.fillRect(45, 80, 150, 30, orange);
      deck.gfx.fillRect(45, 120, 150, 30, teal);
      deck.gfx.fillRect(45, 160, 150, 30, purple);
      break;
    }

    case 2:   // shapes with deck.gfx — center is (120, 120)
      deck.clear(0x3008);
      deck.centerText("shapes", 40, 1, TFT_WHITE);
      // CUSTOMIZE: move the shapes, change sizes and colors
      deck.gfx.fillCircle(120, 120, 50, 0xC97F);       // filled circle
      deck.gfx.drawCircle(120, 120, 70, TFT_WHITE);    // outline
      deck.gfx.drawLine(50, 190, 190, 190, TFT_GREEN); // line
      break;

    case 3:   // free-position text with print()
      deck.clear(TFT_BLACK);
      deck.gfx.setTextSize(2);
      deck.gfx.setTextColor(0xC97F);
      deck.gfx.setCursor(60, 100);      // x, y = top-left of the text
      deck.gfx.print("print() at");     // CUSTOMIZE: write anything you like
      deck.gfx.setCursor(60, 125);
      deck.gfx.print("any position");
      break;
  }

  // page indicator + hint (all pages)
  deck.gfx.setTextSize(1);
  deck.gfx.setTextColor(0x9BB5);
  deck.gfx.setCursor(88, 210);
  deck.gfx.printf("page %d/%d", p + 1, N_PAGES);
}

void setup() {
  deck.begin();
  drawPage(0);
}

void loop() {
  deck.update();
  static int page = 0;
  if (deck.pressed(BTN_SELECT)) {       // SELECT = next page
    page = (page + 1) % N_PAGES;
    drawPage(page);
  }
}
