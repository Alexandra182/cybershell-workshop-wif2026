/*
  ================================================================
  EXAMPLE 4 — MENU (CDMenu: the same menu bola8 uses)
  ----------------------------------------------------------------
  CDMenu (part of CyberdeckCore) draws a list of items with a
  highlight box and moves the selection with UP/DOWN:

    CDMenu menu;
    menu.items = ITEMS;      // array of texts
    menu.count = 4;          // how many
    menu.itemY = ITEM_Y;     // Y of each row
    menu.itemX = 56;         // X of the text
    menu.box(35, 164, 19, color);   // highlight box: x, width, height
    menu.colors(normal, selected);  // text colors

    // in loop():
    if (menu.navigate(deck)) redraw();   // UP/DOWN moved 'menu.sel'
    if (deck.pressed(BTN_SELECT)) use(menu.sel);

  This example is a tiny 2-screen app (a mini state machine!):
    MENU   -> pick your favorite color, SELECT confirms
    RESULT -> screen + LED ring show it, CANCEL goes back

  bola8 is exactly this pattern with two more states.
  >>> Look for the "CUSTOMIZE:" comments — those are the lines
  >>> you can safely change to make it your own!
  ================================================================
*/
#include <CyberdeckCore.h>

Cyberdeck deck;
CDMenu    menu;

// CUSTOMIZE: your own menu! Change the 4 options (keep them short)...
const char* ITEMS[]  = { "Pink", "Blue", "Green", "Gold" };
const int   ITEM_Y[] = { 73, 102, 130, 158 };   // one Y per row

// ...and give each option its display color (RGB565) and ring color (r,g,b):
const uint16_t COL565[] = { 0xC97F, 0x34DF, 0x2647, 0xFE40 };
const uint8_t  COL_RGB[][3] = {
  { 255, 40, 120 }, { 40, 120, 255 }, { 40, 220, 80 }, { 255, 180, 0 }
};

enum State { MENU, RESULT };
State state = MENU;

void drawMenu() {
  deck.clear(0x3008);
  deck.centerText("Favorite color?", 44, 1, TFT_WHITE);
  menu.draw(deck);                    // items + highlight box + cursor
  deck.centerText("UP/DOWN move  SELECT ok", 200, 1, 0x9BB5);
}

void drawResult() {
  int s = menu.sel;                   // the item chosen in the menu
  deck.clear(TFT_BLACK);
  deck.centerText("You chose", 70, 1, TFT_WHITE);
  deck.centerText(ITEMS[s], 105, 3, COL565[s]);
  deck.centerText("CANCEL: back", 200, 1, 0x9BB5);
  deck.led(COL_RGB[s][0], COL_RGB[s][1], COL_RGB[s][2]);   // ring matches
}

void setup() {
  deck.begin();
  deck.setLedBrightness(50);

  menu.items = ITEMS;
  menu.count = 4;
  menu.itemY = ITEM_Y;
  menu.itemX = 56;
  menu.box(35, 164, 19, 0xC97F);      // CUSTOMIZE: highlight box color
  menu.colors(0xFFFF, 0xFFFF);        // white text (normal and selected)

  drawMenu();
}

void loop() {
  deck.update();

  switch (state) {
    case MENU:
      if (menu.navigate(deck)) drawMenu();          // selection moved
      if (deck.pressed(BTN_SELECT)) { state = RESULT; drawResult(); }
      break;

    case RESULT:
      if (deck.pressed(BTN_CANCEL)) {
        deck.ledOff();
        state = MENU;
        drawMenu();
      }
      break;
  }
}
