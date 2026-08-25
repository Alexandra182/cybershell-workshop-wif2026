/*
  ================================================================
  EXAMPLE 1 — NEOPIXEL CONTROL (ring of 10 LEDs on GPIO 25)
  ----------------------------------------------------------------
  The NeoPixels are driven by CyberdeckCore using FastLED. The API:

    deck.led(r, g, b);            // ALL LEDs to one color
    deck.ledOff();                // turn all LEDs off
    deck.leds[i] = CRGB(r,g,b);   // write ONE pixel into the buffer...
    deck.showLeds();              // ...then push the buffer to the ring
    deck.setLedBrightness(0-255); // global brightness

  IMPORTANT: never use Adafruit_NeoPixel or neopixelWrite() in the
  same sketch — two drivers on GPIO 25 corrupt the signal.

  This example cycles through 4 demos (3 s each) and shows the
  active one on the display:
    1. solid color (pink)
    2. one color per pixel (0=red ... 9=blue)
    3. rotating rainbow
    4. breathing (fade in/out) in violet

  >>> Look for the "CUSTOMIZE:" comments — those are the lines
  >>> you can safely change to make it your own!
  ================================================================
*/
#include <CyberdeckCore.h>

Cyberdeck deck;

const char* NAMES[] = { "1: solid color", "2: pixel by pixel",
                        "3: rainbow", "4: breathing" };
const int N_DEMOS = 4;

void showDemo(int d) {
  deck.clear(0x3008);
  deck.centerText("NEOPIXELS", 70, 2, 0xC97F);
  deck.centerText(NAMES[d], 125, 1, 0xBC9F);
}

void setup() {
  deck.begin();                 // display + buttons + NeoPixels
  deck.setLedBrightness(60);    // CUSTOMIZE: brightness 0..255 (60 = gentle)
  showDemo(0);
}

void loop() {
  uint32_t t    = millis();
  int      demo = (t / 3000) % N_DEMOS;   // CUSTOMIZE: 3000 = ms per demo

  static int lastDemo = -1;
  if (demo != lastDemo) { lastDemo = demo; showDemo(demo); }

  switch (demo) {
    case 0:                               // all pixels, same color
      deck.led(255, 40, 120);             // CUSTOMIZE: your color! (r, g, b, 0..255 each)
      break;

    case 1:                               // a different color per pixel
      for (int i = 0; i < CD_NUM_PIXELS; i++)
        deck.leds[i] = CHSV(i * 25, 255, 255);   // hue from position (0..255 = color wheel)
      deck.showLeds();
      break;

    case 2:                               // rotating rainbow
      for (int i = 0; i < CD_NUM_PIXELS; i++)
        deck.leds[i] = CHSV(i * 25 + t / 10, 255, 255);
      deck.showLeds();
      break;

    case 3: {                             // violet breathing
      uint8_t brightness = sin8(t / 8);   // CUSTOMIZE: t / 8 — bigger = slower breathing
      for (int i = 0; i < CD_NUM_PIXELS; i++)
        deck.leds[i] = CHSV(200, 255, brightness);  // CUSTOMIZE: 200 = hue (0 red, 96 green, 160 blue, 200 violet)
      deck.showLeds();
      break;
    }
  }

  delay(100);                              // CUSTOMIZE: animation speed (smaller = faster)
}
