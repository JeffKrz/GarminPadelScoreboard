#include "panel.hpp"

using namespace pimoroni;

namespace panel {
namespace {

constexpr int letter_gap = 1;

Hub75 hub75(width, height, nullptr, PANEL_GENERIC, false);
PicoGraphics_PenRGB888 graphics(width, height, nullptr);

void __isr dma_complete() {
  hub75.dma_complete();
}

// The bitmap fonts encode Latin-1 characters as two-byte UTF-8 (C2/C3 xx).
size_t glyph_length(std::string_view text, size_t i) {
  const uint8_t c = static_cast<uint8_t>(text[i]);
  return (c == 0xC2 || c == 0xC3) && i + 1 < text.size() ? 2 : 1;
}

int glyph_width(const Font &font, std::string_view glyph) {
  return bitmap::measure_text(font.font, glyph, font.scale, 0, false);
}

}  // namespace

const Font small{&font6, 1, 6};
const Font normal{&font8, 1, 8};
const Font large{&font8, 2, 16};

void init() {
  hub75.start(dma_complete);
  clear();
  present();
}

PicoGraphics_PenRGB888 &gfx() {
  return graphics;
}

void clear(Rgb color) {
  graphics.set_pen(color.r, color.g, color.b);
  graphics.clear();
}

void fill_rect(int x, int y, int w, int h, Rgb color) {
  graphics.set_pen(color.r, color.g, color.b);
  graphics.rectangle(Rect(x, y, w, h));
}

int measure(const Font &font, std::string_view text) {
  int total = 0;
  for (size_t i = 0; i < text.size(); i += glyph_length(text, i)) {
    if (i > 0) {
      total += letter_gap;
    }
    total += glyph_width(font, text.substr(i, glyph_length(text, i)));
  }
  return total;
}

int draw_text(const Font &font, std::string_view text, int x, int y, Rgb color) {
  graphics.set_font(font.font);
  graphics.set_pen(color.r, color.g, color.b);
  const int start = x;
  for (size_t i = 0; i < text.size(); i += glyph_length(text, i)) {
    const std::string_view glyph = text.substr(i, glyph_length(text, i));
    graphics.text(glyph, Point(x, y), -1, font.scale, 0, 0);
    x += glyph_width(font, glyph) + letter_gap;
  }
  return x - start - (x > start ? letter_gap : 0);
}

void present() {
  hub75.update(&graphics);
}

}  // namespace panel
