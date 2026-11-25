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
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
};

// 3x5 digits, one byte per row, bit 2 = leftmost column.
constexpr uint8_t tiny_digits[3][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},
    {0x02, 0x06, 0x02, 0x02, 0x07},  // 1
    {0x06, 0x01, 0x02, 0x04, 0x07},  // 2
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
  return static_cast<int>(text.size()) * (font.glyph_width() + font.gap) - font.gap;
}

void draw_text(const BlockFont &font, std::string_view text, int x, int y, Rgb color) {
  for (const char c : text) {
    if (const BlockGlyph *glyph = find_block_glyph(c)) {
      // Source row r covers [r*h/7, (r+1)*h/7) so any height is filled edge
      // to edge; columns use the font's own widths.
      for (int row = 0; row < 7; row++) {
        const int top = y + row * font.glyph_height / 7;
        const int bottom = y + (row + 1) * font.glyph_height / 7;
        int left = x;
        for (int col = 0; col < 5; col++) {
          if (glyph->rows[row] & (0x10 >> col)) {
            fill_rect(left, top, font.column_widths[col], bottom - top, color);
          }
          left += font.column_widths[col];
        }
      }
    }
    x += font.glyph_width() + font.gap;
  }
}

void draw_tiny_digit(int digit, int x, int y, Rgb color) {
  if (digit < 1 || digit > 2) {
    return;
  }
  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 3; col++) {
      if (tiny_digits[digit][row] & (0x04 >> col)) {
        fill_rect(x + col, y + row, 1, 1, color);
      }
    }
  }
}

}  // namespace panel
