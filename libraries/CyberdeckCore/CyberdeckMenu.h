/*
  ======================================================================
  CyberdeckMenu - Menú de lista genérico y reutilizable
  ----------------------------------------------------------------------
  Un menú = lista de textos + índice seleccionado + dibujo con resaltado.
  Sirve para los 3 firmwares (modos de la Bola 8, hábitos, presets...).

  Idea: el CHROME (fondo, título, pistas, iconos) lo dibuja el sketch
  (es distinto en cada firmware). Este helper solo dibuja los ITEMS con
  la caja de resaltado, y mueve la selección con UP/DOWN.

      CDMenu menu;
      void setup() {
        menu.items = MODOS;  menu.count = 4;  menu.itemY = MODOS_Y;
        menu.itemX = 56;
        menu.box(35, 164, 19, 0x92DD);   // x, ancho, alto, color caja
        menu.colors(0xFFFF, 0xFFFF);     // texto normal, texto seleccionado
      }
      void loop() {
        deck.update();
        if (menu.navigate(deck)) draw();     // UP/DOWN cambian 'sel'
        if (deck.pressed(BTN_SELECT)) usar(menu.sel);
      }

  Nota: la fuente/tamaño activos son los que uses; el menú fija el tamaño
  con 'textSize' (por defecto 2) y NO cambia la fuente (usa la activa).
  Se incluye desde CyberdeckCore.h (necesita la clase Cyberdeck).
  ======================================================================
*/
#ifndef CYBERDECK_MENU_H
#define CYBERDECK_MENU_H

#include <Arduino.h>

class CDMenu {
public:
  // ---- contenido (obligatorio configurarlos) ----
  const char* const* items = nullptr;  // arreglo de textos
  const int*         itemY  = nullptr;  // Y de cada item (arreglo de 'count')
  uint8_t            count  = 0;        // cuántos items
  uint8_t            sel    = 0;        // item resaltado (0..count-1)

  // ---- estilo (con valores por defecto tipo Bola 8) ----
  int      itemX        = 56;      // x del texto de cada item
  uint8_t  textSize     = 2;       // tamaño de fuente de los items
  uint16_t textColor    = 0xFFFF;  // texto de item NO seleccionado
  uint16_t selTextColor = 0xFFFF;  // texto del item seleccionado

  // caja de resaltado (relativa a la Y del item)
  int      boxX = 35, boxW = 164, boxH = 19;
  int      boxDY = -2;             // desfase vertical de la caja respecto al texto
  uint16_t boxColor = 0xFFFF;

  // cursor (opcional) a la izquierda del item seleccionado
  bool        showCursor = true;
  const char* cursor     = ">";
  int         cursorX    = 42;
  int         cursorDY   = 1;      // desfase vertical del cursor respecto al texto

  // ---- atajos de configuración ----
  void box(int x, int w, int h, uint16_t color) {
    boxX = x; boxW = w; boxH = h; boxColor = color;
  }
  void colors(uint16_t normal, uint16_t seleccionado) {
    textColor = normal; selTextColor = seleccionado;
  }

  // ---- navegación: UP/DOWN mueven 'sel' (con auto-repetición) ----
  // Devuelve true si la selección cambió (para redibujar solo entonces).
  bool navigate(Cyberdeck& deck) {
    if (count == 0) return false;
    bool changed = false;
    if (deck.repeat(BTN_UP))   { sel = (sel + count - 1) % count; changed = true; }
    if (deck.repeat(BTN_DOWN)) { sel = (sel + 1) % count;         changed = true; }
    return changed;
  }

  // ---- dibujar: items + caja + cursor sobre 'sel' ----
  // Llamar DESPUÉS de dibujar el chrome del sketch (fondo/título/pistas).
  void draw(Cyberdeck& deck) {
    if (items == nullptr || itemY == nullptr) return;
    auto& g = deck.gfx;
    g.setTextSize(textSize);
    for (uint8_t i = 0; i < count; i++) {
      int y = itemY[i];
      if (i == sel) {
        g.fillRect(boxX, y + boxDY, boxW, boxH, boxColor);
        g.setTextColor(selTextColor);
        if (showCursor && cursor) g.drawString(cursor, cursorX, y + cursorDY);
      } else {
        g.setTextColor(textColor);
      }
      g.drawString(items[i], itemX, y);
    }
  }
};

#endif // CYBERDECK_MENU_H
