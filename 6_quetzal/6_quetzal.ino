/*
  ================================================================
  EXAMPLE 6 — THE SHEMINDS QUETZAL (image + twinkling stars)
  ----------------------------------------------------------------
  The quetzal (Guatemala's national bird!) on the SheMinds purple,
  with its little ✦ stars twinkling around it.

  The image lives in quetzal_img.h: every pixel is a 16-bit number
  with its color (RGB565 format), stored in flash memory. It was
  generated from quetzal.png with the purple background baked in.

  This is how bola8's boot animation works too — RGB565 arrays
  drawn with deck.gfx.pushImage(). Make your own at
  https://lopaka.app (export as RGB565).

  Libraries: CyberdeckCore + LovyanGFX.

  >>> Look for the "CUSTOMIZE:" comments — those are the lines
  >>> you can safely change to make it your own!
  ================================================================
*/
#include <CyberdeckCore.h>
#include "quetzal_img.h"
#include "jaguar_img.h"

Cyberdeck deck;

// CUSTOMIZE: colors and twinkle speed
uint16_t BG_COLOR     = 0x3008;   // SheMinds purple (same as the image)
uint16_t STAR_BRIGHT  = 0xBC9F;   // bright lavender
uint16_t STAR_DIM     = 0x6252;   // dim lavender
int      TWINKLE_MS   = 600;      // how often the stars twinkle

// Corner where the image starts (centered)
const int X0 = (240 - QIMG_W) / 2;
const int Y0 = (240 - QIMG_H) / 2;

// A 4-point star, like the ones in the logo ✦
void star(int x, int y, int s, uint16_t color) {
  deck.gfx.drawFastVLine(x, y - s, 2 * s + 1, color);
  deck.gfx.drawFastHLine(x - s, y, 2 * s + 1, color);
  deck.gfx.fillRect(x - 1, y - 1, 3, 3, color);
}

// The stars around the bird (outside the image).
// They "shine": half bright and half dim — then the other way around.
// CUSTOMIZE: move the stars (x, y), resize them (s), or add more!
void drawStars(bool alternate) {
  star( 50,  60, 5, alternate ? STAR_BRIGHT : STAR_DIM);
  star( 46, 100, 7, alternate ? STAR_DIM    : STAR_BRIGHT);
  star(192,  80, 6, alternate ? STAR_DIM    : STAR_BRIGHT);
  star(186, 160, 4, alternate ? STAR_BRIGHT : STAR_DIM);
}

void setup() {
  deck.begin();
  deck.clear(BG_COLOR);
  // draw the whole image in one go, straight from flash memory
  // (the array already has the bytes in the order the screen expects)
  //deck.gfx.pushImage(X0, Y0, QIMG_W, QIMG_H, QIMG);
  deck.gfx.pushImage(59, 62, 120, 120, image_jaguar_pixels,(uint16_t)0x0000);
  drawStars(true);
}

void loop() {
  static uint32_t tTwinkle = 0;
  static bool alternate = false;
  if (millis() - tTwinkle >= (uint32_t)TWINKLE_MS) {
    tTwinkle = millis();
    alternate = !alternate;
    drawStars(alternate);
  }
}
