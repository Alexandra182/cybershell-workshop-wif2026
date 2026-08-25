/*
  splash.h — Reusable boot (splash) animation
  ======================================================
  Plays the frame animation (RGB565) ONCE and reports when it ends.
  Non-blocking: driven by millis(), like the rest of the firmware,
  so you can handle buttons while it runs.

  Usage in the .ino:
      #include "splash.h"
      SplashAnim splash;
      // in setup:              goTo(SPLASH);
      // in drawState():        case SPLASH: splash.begin(deck); break;
      // in loop, SPLASH case:  if (splash.update(deck)) goTo(IDLE);

  The frames, their size, and position are defined in splash_frames.h.

  Parameters (define BEFORE the #include to override, or edit here):
    SPLASH_FPS           frames per second
    SPLASH_HOLD_LAST_MS  extra time the last frame stays on screen
    SPLASH_BG            background color (the Oracle violet)

  Note: draws OPAQUE (frames must come with their background baked in).
  It is the lightest way: 0 extra RAM. Flash holds the frames (~44 KB each).
*/
#pragma once
#include <CyberdeckCore.h>
#include "splash_frames.h"

#ifndef SPLASH_FPS
#define SPLASH_FPS 8
#endif
#ifndef SPLASH_HOLD_LAST_MS
#define SPLASH_HOLD_LAST_MS 1200
#endif
#ifndef SPLASH_BG
#define SPLASH_BG 0x3008
#endif
#ifndef SPLASH_TRANSPARENT
// -1 = opaque drawing (frames with baked-in background, the lightest).
// 0x0000 (or another color) = that color is NOT drawn; SPLASH_BG shows through.
#define SPLASH_TRANSPARENT -1
#endif

class SplashAnim {
public:
  // Restarts the animation and draws the first frame.
  void begin(Cyberdeck& deck) {
    _idx = 0;
    _t   = millis();
    deck.gfx.fillScreen(SPLASH_BG);
    if (SPLASH_N_FRAMES > 0) draw(deck);
  }

  // Advances the animation. Returns true ONCE: when it has finished
  // (showed the last frame for its hold time).
  bool update(Cyberdeck& deck) {
    if (SPLASH_N_FRAMES == 0) return true;      // no frames: finish now

    const bool last = (_idx >= SPLASH_N_FRAMES - 1);
    uint32_t period = 1000 / SPLASH_FPS;
    if (last) period += SPLASH_HOLD_LAST_MS;

    if (millis() - _t >= period) {
      if (last) return true;                    // cycle is over
      _t = millis();
      _idx++;
      draw(deck);
    }
    return false;
  }

  // Redraws the current frame (in case you need to refresh the screen).
  void draw(Cyberdeck& deck) {
#if SPLASH_TRANSPARENT < 0
    // Opaque: the frame fully covers the previous one.
    deck.gfx.pushImage(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H, SPLASH_FRAMES[_idx]);
#else
    // Transparent: clear the area with the background, then draw the frame
    // letting the transparent color through (so frames don't pile up).
    deck.gfx.fillRect(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H, SPLASH_BG);
    deck.gfx.pushImage(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H,
                       SPLASH_FRAMES[_idx], (uint16_t)SPLASH_TRANSPARENT);
#endif
  }

private:
  uint8_t  _idx = 0;
  uint32_t _t   = 0;
};
