# CyberShell Workshop — Women in FIT 2026

Code for the SheMinds **CyberShell** board (ESP32 Wrover, round 240×240
display, 10 NeoPixels, 4 buttons). Examples build up step by step to the
final project, **bola8** — a Magic 8-Ball oracle you can customize.

## Examples

| Sketch | What it teaches |
|---|---|
| `1_neopixels` | the LED ring: colors, pixels, rainbow, breathing |
| `2_buttons` | the 4 buttons + serial monitor (UART, both directions) |
| `3_display` | drawing on the screen: text, RGB565 colors, shapes |
| `4_menu` | `CDMenu` — the same menu bola8 uses |
| `5_dice` | random numbers + a small state machine |
| `6_quetzal` | showing an image (with twinkling stars) |
| `bola8` | the full oracle — look for the `CUSTOMIZE:` comments! |

## Uploading

Arduino IDE: board **ESP32 Dev Module** (or ESP32 Wrover Module),
partition scheme **Huge APP**, 115200 baud. Set the sketchbook to this
folder so the `libraries/` here (CyberdeckCore, LovyanGFX, FastLED 3.7.8)
are used. Close the Serial Monitor before uploading — it holds the port.

## Make your own image (like the quetzal) with Lopaka

The quetzal in `6_quetzal` and the brain animation in `bola8` are just
arrays of pixels (RGB565 format) stored in flash. To make your own:

1. Go to **https://lopaka.app** and sign in (free).
2. Create a project: platform **"TFT_eSPI, M5, Lovyan"**, Screen Size
   **Custom** + **Rounded**, **240**:

   ![Lopaka new project settings](docs/lopaka_new_project.png)
3. Add an **Image** layer and upload your picture (PNG works best —
   small, e.g. 100–150 px, and with the background color baked in).
4. Open the **code panel** and copy the generated
   `image_..._pixels[]` array (the `uint16_t` one).
5. Paste it into a `.h` file in your sketch folder and draw it:

   ```cpp
   #include "my_image.h"
   deck.gfx.pushImage(x, y, WIDTH, HEIGHT, image_my_image_pixels);
   ```

If the colors come out wrong (blue and orange swapped), add
`deck.gfx.setSwapBytes(true);` once in `setup()` before drawing.

Several images shown one after the other = an animation — that is
exactly how the bola8 brain works (see `bola8/splash_frames.h`).
