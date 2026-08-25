/*
  leds.h — Reusable NeoPixel patterns (the Oracle's ring)
  ================================================================
  10 NeoPixels on GPIO 25. Non-blocking: driven by millis() and
  refreshed at ~30 fps from loop().

  IMPORTANT: the NeoPixels are initialized and owned by CyberdeckCore
  via FastLED (deck.leds[] / deck.showLeds()). Here we ONLY write to
  that buffer — no Adafruit_NeoPixel, no neopixelWrite(): a second
  driver on the same pin corrupts the signal (all-white LEDs).

  Usage in the .ino:
      #include "leds.h"
      Leds leds;
      // setup:                 leds.begin();     (after deck.begin())
      // on entering a state:   leds.setMode(LED_SPLASH / LED_THINKING / ...);
      // answer with a color:   leds.answerHue(hue); leds.setMode(LED_ANSWER);
      // loop (every pass):     leds.update();

  Hues stay in 0..65535 (Adafruit style) so the .ino stays untouched;
  FastLED uses 0..255, so here they get divided by 256.
*/
#pragma once
#include <CyberdeckCore.h>

extern Cyberdeck deck;          // the deck.leds[] buffer lives in the core

#ifndef LED_BRIGHTNESS
#define LED_BRIGHTNESS 120      // 0..255 (global brightness, watch the current)
#endif
#define LED_COUNT CD_NUM_PIXELS // 10 on the SheMinds PCB (set by the core)

enum LedMode : uint8_t { LED_OFF, LED_SPLASH, LED_IDLE, LED_THINKING, LED_ANSWER };

class Leds {
public:
  void begin() {
    deck.setLedBrightness(LED_BRIGHTNESS);
    deck.ledOff();
  }

  void setMode(LedMode m)      { _mode = m; _t0 = millis(); }
  void answerHue(uint16_t hue) { _hue = hue; }   // answer color (HSV 0..65535)

  void update() {
    uint32_t now = millis();
    if (now - _last < 33) return;   // ~30 fps
    _last = now;
    uint32_t t = now - _t0;
    switch (_mode) {
      case LED_SPLASH:   fxSplash(t);   break;
      case LED_IDLE:     fxIdle(t);     break;
      case LED_THINKING: fxThinking(t); break;
      case LED_ANSWER:   fxAnswer(t);   break;
      default:
        for (int i = 0; i < LED_COUNT; i++) deck.leds[i] = CRGB::Black;
        break;
    }
    deck.showLeds();
  }

private:
  LedMode  _mode = LED_OFF;
  uint32_t _t0 = 0, _last = 0;
  uint16_t _hue = 58000;   // pink by default

  static uint8_t clamp8(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

  // Paints one pixel with an Adafruit-style hue (0..65535)
  void pix(int i, uint16_t hue16, uint8_t sat, uint8_t val) {
    deck.leds[i] = CHSV(hue16 >> 8, sat, val);
  }

  // Breathing 0..255 with the given period (FastLED sine table)
  uint8_t breath(uint32_t t, uint16_t periodMs) {
    uint16_t phase = (uint32_t)(t % periodMs) * 255 / periodMs;   // 0..255
    return sin8(phase);
  }

  // SPLASH: spinning comet, bright head + fading tail (violet->pink)
  void fxSplash(uint32_t t) {
    int head = (t / 45) % LED_COUNT;
    for (int i = 0; i < LED_COUNT; i++) {
      int d   = (head - i + LED_COUNT) % LED_COUNT;   // distance behind the head
      int val = clamp8(255 - d * 48);
      uint16_t hue = 49500 + i * 950;                 // violet -> pink sweep
      pix(i, hue, 255, val);
    }
  }

  // IDLE (menu): slow, dim breathing in violet
  void fxIdle(uint32_t t) {
    uint8_t br = 25 + (breath(t, 2600) * 45 >> 8);    // ~25..70
    for (int i = 0; i < LED_COUNT; i++)
      pix(i, 50200, 235, br);
  }

  // THINKING: medium breathing + an orbiting dot (processing)
  void fxThinking(uint32_t t) {
    uint8_t br  = 40 + (breath(t, 1400) * 70 >> 8);   // ~40..110
    int    head = (t / 90) % LED_COUNT;
    for (int i = 0; i < LED_COUNT; i++) {
      int v = br;
      int d = (head - i + LED_COUNT) % LED_COUNT;
      if (d <= 2) v = clamp8(v + (170 - d * 60));     // highlight the orbiting dot
      pix(i, 50500, 240, v);
    }
  }

  // ANSWER: quick bloom to the mode color, then glow with sparkles
  void fxAnswer(uint32_t t) {
    int val;
    if (t < 260) val = (int)(t * 220 / 260);          // bloom 0..220
    else         val = 150 + (breath(t, 1800) * 60 >> 8);  // glow 150..210
    for (int i = 0; i < LED_COUNT; i++) {
      int v = val;
      if (t > 260 && random(120) == 0) v = 255;       // occasional sparkle
      pix(i, _hue, 220, clamp8(v));
    }
  }
};
