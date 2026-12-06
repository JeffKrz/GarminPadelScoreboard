#include "libraries/bitmap_fonts/font6_data.hpp"
#include "libraries/bitmap_fonts/font8_data.hpp"
#include "panel.hpp"

#include <algorithm>
#include <cmath>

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

// --- Stroke font geometry ----------------------------------------------------
// Glyphs are built from line segments (arcs are split into short segments)
// inside the pen-centre box [0,w] x [0,h], where w and h are the glyph size
// minus the stroke width. Angles are in degrees with y pointing down:
// 0 = right, 90 = bottom, 180 = left, 270 = top.

struct Segment {
  float x0, y0, x1, y1;
};

class Path {
 public:
  static constexpr int max_segments = 96;

  void line(float x0, float y0, float x1, float y1) {
    if (count_ < max_segments) {
      segments_[count_++] = {x0, y0, x1, y1};
    }
  }

  void arc(float cx, float cy, float rx, float ry, float from_deg, float to_deg) {
    const float sweep = to_deg - from_deg;
    const int steps = std::max(3, static_cast<int>(std::fabs(sweep) / 15.0f));
    float px = cx + rx * std::cos(from_deg * deg);
    float py = cy + ry * std::sin(from_deg * deg);
    for (int i = 1; i <= steps; i++) {
      const float a = (from_deg + sweep * i / steps) * deg;
      const float x = cx + rx * std::cos(a);
      const float y = cy + ry * std::sin(a);
      line(px, py, x, y);
      px = x;
      py = y;
    }
  }

  // Mirrors the whole glyph through its centre (turns a 6 into a 9).
  void rotate_half_turn(float w, float h) {
    for (int i = 0; i < count_; i++) {
      Segment &s = segments_[i];
      s = {w - s.x0, h - s.y0, w - s.x1, h - s.y1};
    }
  }

  int count() const { return count_; }
  const Segment &operator[](int i) const { return segments_[i]; }

 private:
  static constexpr float deg = 3.14159265f / 180.0f;
  Segment segments_[max_segments];
  int count_ = 0;
};

// Builds glyph `c` into `p`. Returns false for characters the font lacks.
bool build_glyph(char c, float w, float h, Path &p) {
  const float r = w / 2;  // Bowls are as round as the glyph is wide.
  switch (c) {
    case '0':  // Stadium: round top and bottom, straight sides.
      p.arc(r, r, r, r, 180, 360);
      p.line(w, r, w, h - r);
      p.arc(r, h - r, r, r, 0, 180);
      p.line(0, h - r, 0, r);
      return true;
    case '1':
      p.line(w * 0.62f, 0, w * 0.62f, h);
      p.line(w * 0.62f, 0, w * 0.08f, h * 0.24f);
      return true;
    case '2':
      p.arc(r, r, r, r, 180, 380);
      p.line(r + r * 0.94f, r + r * 0.34f, 0, h);
      p.line(0, h, w, h);
      return true;
    case '3': {
      const float q = h / 4;
      p.arc(r, q, r, q, 200, 450);
      p.arc(r, 3 * q, r, q, 270, 520);
      return true;
    }
    case '4':
      p.line(w * 0.74f, 0, w * 0.74f, h);
      p.line(w * 0.74f, 0, 0, h * 0.66f);
      p.line(0, h * 0.66f, w, h * 0.66f);
      return true;
    case '5': {
      const float cy = h * 0.69f, ry = h * 0.31f;
      p.line(w, 0, w * 0.06f, 0);
      p.line(w * 0.06f, 0, w * 0.02f, h * 0.45f);
      p.arc(r, cy, r, ry, 212, 515);
      return true;
    }
    case '6':
    case '9': {
      // A low, flat bowl keeps the hook clear of it even at 7px tall.
      const float cy = h * 0.71f, ry = h * 0.29f;
      p.arc(r, cy, r, ry, 0, 360);
      p.line(0, cy, 0, r);
      p.arc(r, r, r, r, 180, 325);
      if (c == '9') {
        p.rotate_half_turn(w, h);
      }
      return true;
    }
    case '7':
      p.line(0, 0, w, 0);
      p.line(w, 0, w * 0.3f, h);
      return true;
    case '8':
      p.arc(r, h * 0.23f, r * 0.86f, h * 0.23f, 0, 360);
      p.arc(r, h * 0.73f, r, h * 0.27f, 0, 360);
      return true;
    case 'A':  // Rounded arch with a crossbar.
      p.line(0, h, 0, r);
      p.arc(r, r, r, r, 180, 360);
      p.line(w, r, w, h);
      p.line(0, h * 0.58f, w, h * 0.58f);
      return true;
    case 'D':
      p.line(0, 0, 0, h);
      p.line(0, 0, w - r, 0);
      p.arc(w - r, r, r, r, 270, 360);
      p.line(w, r, w, h - r);
      p.arc(w - r, h - r, r, r, 0, 90);
      p.line(w - r, h, 0, h);
      return true;
    case 'E':
      p.line(w, 0, 0, 0);
      p.line(0, 0, 0, h);
      p.line(0, h, w, h);
      p.line(0, h / 2, w * 0.8f, h / 2);
      return true;
    case 'I':
      p.line(r, 0, r, h);
      p.line(w * 0.2f, 0, w * 0.8f, 0);
      p.line(w * 0.2f, h, w * 0.8f, h);
      return true;
    case 'N':
      p.line(0, h, 0, 0);
      p.line(0, 0, w, h);
      p.line(w, h, w, 0);
      return true;
    case 'S': {
      const float q = h / 4;
      p.arc(r, q, r, q, 90, 340);
      p.arc(r, 3 * q, r, q, 270, 520);
      return true;
    }
    case 'T':
      p.line(0, 0, w, 0);
      p.line(r, 0, r, h);
      return true;
    case 'W': {  // Rounded: three uprights joined by two bowls at the bottom.
      const float q = r / 2;
      p.line(0, 0, 0, h - q);
      p.arc(q, h - q, q, q, 0, 180);
      p.line(r, h * 0.3f, r, h - q);
      p.arc(r + q, h - q, q, q, 0, 180);
      p.line(w, 0, w, h - q);
      return true;
    }
    case '-':
      p.line(w * 0.12f, h / 2, w * 0.88f, h / 2);
      return true;
    default:
      return false;
  }
}

float distance2_to_segment(float px, float py, const Segment &s) {
  const float dx = s.x1 - s.x0, dy = s.y1 - s.y0;
  const float length2 = dx * dx + dy * dy;
  float t = length2 > 0 ? ((px - s.x0) * dx + (py - s.y0) * dy) / length2 : 0;
  t = std::clamp(t, 0.0f, 1.0f);
  const float ex = s.x0 + t * dx - px, ey = s.y0 + t * dy - py;
  return ex * ex + ey * ey;
}

// Draws one glyph with its top-left corner at (x, y).
void draw_glyph(const ScoreFont &font, char c, int x, int y, Rgb color) {
  const float half = font.stroke / 2;
  const float w = std::max(0.0f, font.width - font.stroke);
  const float h = std::max(0.0f, font.glyph_height - font.stroke);
  Path path;
  if (!build_glyph(c, w, h, path)) {
    return;
  }
  for (int row = 0; row < font.glyph_height; row++) {
    for (int col = 0; col < font.width; col++) {
      // Pixel centre in the pen-centre coordinate system.
      const float px = col + 0.5f - half, py = row + 0.5f - half;
      float d2 = 1e9f;
      for (int i = 0; i < path.count(); i++) {
        d2 = std::min(d2, distance2_to_segment(px, py, path[i]));
      }
      // Crisp pixels only: on when the pixel centre lies under the pen.
      if (d2 <= half * half) {
        fill_rect(x + col, y + row, 1, 1, color);
      }
    }
  }
}

// 3x5 digits, one byte per row, bit 2 = leftmost column.
constexpr uint8_t tiny_digits[3][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},
    {0x02, 0x06, 0x02, 0x02, 0x07},  // 1
    {0x06, 0x01, 0x02, 0x04, 0x07},  // 2
};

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

int measure(const ScoreFont &font, std::string_view text) {
  if (text.empty()) {
    return 0;
  }
  return static_cast<int>(text.size()) * (font.glyph_width() + font.gap) - font.gap;
}

void draw_text(const ScoreFont &font, std::string_view text, int x, int y, Rgb color) {
  for (const char c : text) {
    draw_glyph(font, c, x, y, color);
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
