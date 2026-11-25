#pragma once

#include <cstdint>
#include <string_view>

#include "libraries/interstate75/interstate75.hpp"
#include "libraries/pico_graphics/pico_graphics.hpp"

// The 64x32 Hub75 panel on the Interstate 75W, plus the text helpers the
// views share. Text is drawn one glyph at a time so letter spacing is ours
// to control (PicoGraphics' own spacing is too loose for a 64px panel).
namespace panel {

constexpr int width = 64;
constexpr int height = 32;

struct Rgb {
  uint8_t r, g, b;
};

struct Font {
  const bitmap::font_t *font;
  uint8_t scale;
  int height;
};

extern const Font small;   // font6, 6px tall
extern const Font normal;  // font8, 8px tall
extern const Font large;   // font8 x2, 16px tall

// Must run before the CYW43 (Wi-Fi/Bluetooth) driver starts: Hub75 claims
// PIO0 state machines 0 and 1, the radio then takes what is left.
void init();

pimoroni::PicoGraphics_PenRGB888 &gfx();

void clear(Rgb color = {0, 0, 0});
void fill_rect(int x, int y, int w, int h, Rgb color);

int measure(const Font &font, std::string_view text);
// Draws `text` with its top-left corner at (x, y); returns the width drawn.
int draw_text(const Font &font, std::string_view text, int x, int y, Rgb color);

// Pushes the frame buffer to the panel.
void present();

}  // namespace panel
