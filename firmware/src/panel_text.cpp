#include "libraries/bitmap_fonts/font6_data.hpp"
#include "libraries/bitmap_fonts/font8_data.hpp"
#include "panel.hpp"

namespace panel {
namespace {

// Text is drawn one glyph at a time so letter spacing is ours to control
// (PicoGraphics' own spacing is too loose for a 64px panel).
constexpr int letter_gap = 1;

// The bitmap fonts encode Latin-1 characters as two-byte UTF-8 (C2/C3 xx).
size_t glyph_length(std::string_view text, size_t i) {
  const uint8_t c = static_cast<uint8_t>(text[i]);
  return (c == 0xC2 || c == 0xC3) && i + 1 < text.size() ? 2 : 1;
}

int glyph_width(const Font &font, std::string_view glyph) {
  return bitmap::measure_text(font.font, glyph, font.scale, 0, false);
}

// 5x7 block glyphs, one byte per row, bit 4 = leftmost column.
struct BlockGlyph {
  char c;
  uint8_t rows[7];
};

constexpr BlockGlyph block_glyphs[] = {
    {'0', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
};

const BlockGlyph *find_block_glyph(char c) {
  for (const BlockGlyph &glyph : block_glyphs) {
    if (glyph.c == c) {
      return &glyph;
    }
  }
  return nullptr;
}

}  // namespace

const Font small{&font6, 1, 6};
const Font normal{&font8, 1, 8};
const Font large{&font8, 2, 16};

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
  const auto rect = [color](int32_t rx, int32_t ry, int32_t rw, int32_t rh) {
    fill_rect(rx, ry, rw, rh, color);
  };
  const int start = x;
  for (size_t i = 0; i < text.size(); i += glyph_length(text, i)) {
    const std::string_view glyph = text.substr(i, glyph_length(text, i));
    bitmap::text(font.font, rect, glyph, x, y, -1, font.scale, 0, false, 0);
    x += glyph_width(font, glyph) + letter_gap;
  }
  return x - start - (x > start ? letter_gap : 0);
}

int measure(const BlockFont &font, std::string_view text) {
  if (text.empty()) {
    return 0;
  }
  return static_cast<int>(text.size()) * (font.glyph_width + font.gap) - font.gap;
}

void draw_text(const BlockFont &font, std::string_view text, int x, int y, Rgb color) {
  for (const char c : text) {
    if (const BlockGlyph *glyph = find_block_glyph(c)) {
      // Source pixel (col, row) covers [col*w/5, (col+1)*w/5) etc., so any
      // glyph size is filled edge to edge without gaps.
      for (int row = 0; row < 7; row++) {
        const int top = y + row * font.glyph_height / 7;
        const int bottom = y + (row + 1) * font.glyph_height / 7;
        for (int col = 0; col < 5; col++) {
          if (glyph->rows[row] & (0x10 >> col)) {
            const int left = x + col * font.glyph_width / 5;
            const int right = x + (col + 1) * font.glyph_width / 5;
            fill_rect(left, top, right - left, bottom - top, color);
          }
        }
      }
    }
    x += font.glyph_width + font.gap;
  }
}

}  // namespace panel
