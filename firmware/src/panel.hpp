#pragma once

#include <cstdint>
#include <string_view>

#include "libraries/bitmap_fonts/bitmap_fonts.hpp"

// Drawing on the 64x32 panel. Only init/clear/fill_rect/present touch the
// hardware (panel_hub75.cpp); text drawing is built on fill_rect
// (panel_text.cpp), so a host build can render the same views to an image
// (tools/preview.cpp).
namespace panel {

constexpr int width = 64;
constexpr int height = 32;

struct Rgb {
  uint8_t r, g, b;
};

// --- Hardware (panel_hub75.cpp, or panel_host.cpp for the preview) ---------

// Must run before the CYW43 (Wi-Fi/Bluetooth) driver starts: Hub75 claims
// PIO0 state machines 0 and 1, the radio then takes what is left.
void init();
void clear(Rgb color = {0, 0, 0});
void fill_rect(int x, int y, int w, int h, Rgb color);
// Pushes the frame buffer to the panel.
void present();

// --- Bitmap fonts (panel_text.cpp) -------------------------------------------

struct Font {
  const bitmap::font_t *font;
  uint8_t scale;
  int height;
};

extern const Font small;   // font6, 6px tall
extern const Font normal;  // font8, 8px tall
extern const Font large;   // font8 x2, 16px tall

int measure(const Font &font, std::string_view text);
// Draws `text` with its top-left corner at (x, y); returns the width drawn.
int draw_text(const Font &font, std::string_view text, int x, int y, Rgb color);

// --- Block font (panel_text.cpp) ---------------------------------------------
//
// A 5x7 pixel font (0-9, A, D, E, I, N, S, T, W, '-') stretched so the score
// can fill the panel. Each source column gets its own width, so outer strokes
// can stay thick when the glyph is narrow. Unknown characters draw as blanks.

struct BlockFont {
  int column_widths[5];
  int glyph_height;
  int gap;

  constexpr int glyph_width() const {
    return column_widths[0] + column_widths[1] + column_widths[2] + column_widths[3] + column_widths[4];
  }
};

int measure(const BlockFont &font, std::string_view text);
void draw_text(const BlockFont &font, std::string_view text, int x, int y, Rgb color);

// A 3x5 digit (1 or 2) for the serving player.
void draw_tiny_digit(int digit, int x, int y, Rgb color);

}  // namespace panel
