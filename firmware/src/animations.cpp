#include "animations.hpp"

#include <cmath>
#include <cstdio>

#include "panel.hpp"

namespace animations {
namespace {

using panel::Rgb;

constexpr int game_ms = 2000;
constexpr int set_ms = 5000;

constexpr Rgb team_colors[2] = {{0, 170, 255}, {255, 110, 0}};
constexpr Rgb white{255, 255, 255};
constexpr Rgb gold{255, 200, 0};

// Big text: 13px wide, 21px tall glyphs; "SET" and "6-4" are 43px wide.
constexpr panel::BlockFont big_font{{3, 2, 3, 2, 3}, 21, 2};
// Score digits during the game animation: same shape as the scoreboard.
constexpr panel::BlockFont score_font{{3, 2, 3, 2, 3}, 24, 2};

Rgb scale(Rgb c, float f) {
  if (f < 0) f = 0;
  if (f > 1) f = 1;
  return {static_cast<uint8_t>(c.r * f), static_cast<uint8_t>(c.g * f), static_cast<uint8_t>(c.b * f)};
}

Rgb hue(float h) {
  h = std::fmod(h, 360.0f);
  if (h < 0) h += 360.0f;
  const float x = 1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f);
  float r = 0, g = 0, b = 0;
  switch (static_cast<int>(h / 60.0f)) {
    case 0: r = 1; g = x; break;
    case 1: r = x; g = 1; break;
    case 2: g = 1; b = x; break;
    case 3: g = x; b = 1; break;
    case 4: r = x; b = 1; break;
    default: r = 1; b = x; break;
  }
  return {static_cast<uint8_t>(r * 255), static_cast<uint8_t>(g * 255), static_cast<uint8_t>(b * 255)};
}

// Deterministic pseudo-random value in [0, 1) for (seed, i).
float noise(uint32_t seed, uint32_t i) {
  uint32_t x = seed * 0x9E3779B1u ^ (i + 0x7F4A7C15u) * 0x85EBCA77u;
  x ^= x >> 15;
  x *= 0x2C1B3C6Du;
  x ^= x >> 12;
  return static_cast<float>(x & 0xFFFFFF) / static_cast<float>(0x1000000);
}

void pixel(int x, int y, Rgb c) {
  if (x >= 0 && x < panel::width && y >= 0 && y < panel::height) {
    panel::fill_rect(x, y, 1, 1, c);
  }
}

// A firework burst: particles fly out from (cx, cy), fall and fade.
void burst(uint32_t seed, float cx, float cy, float t_s, Rgb color) {
  constexpr int particles = 28;
  constexpr float life = 1.1f;
  constexpr float gravity = 30.0f;
  if (t_s < 0 || t_s > life) {
    return;
  }
  for (int i = 0; i < particles; i++) {
    const float angle = noise(seed, i * 2) * 6.2831853f;
    const float speed = 14.0f + noise(seed, i * 2 + 1) * 22.0f;
    const float x = cx + std::cos(angle) * speed * t_s;
    const float y = cy + std::sin(angle) * speed * t_s + 0.5f * gravity * t_s * t_s;
    const float fade = 1.0f - t_s / life;
    // Some sparks flicker white for a glittery look.
    const bool glitter = noise(seed + static_cast<uint32_t>(t_s * 20), i) < 0.2f;
    pixel(static_cast<int>(x), static_cast<int>(y), scale(glitter ? white : color, fade));
  }
}

// Random twinkling stars over the whole panel.
void twinkle(uint32_t seed, int t_ms, Rgb color, int count) {
  for (int i = 0; i < count; i++) {
    const int x = static_cast<int>(noise(seed, i * 3) * panel::width);
    const int y = static_cast<int>(noise(seed, i * 3 + 1) * panel::height);
    const float phase = noise(seed, i * 3 + 2) * 6.2831853f;
    const float b = 0.5f + 0.5f * std::sin(t_ms / 120.0f + phase);
    pixel(x, y, scale(color, b * b));
  }
}

// --- Game: ~2 s -------------------------------------------------------------
// A bar in the winner's colour sweeps across from the winner's side, then the
// game score pops in with a pulsing frame, the winner's games highlighted.
void draw_game(const Params &p, int t) {
  const int winner = static_cast<int>(p.winner);
  const Rgb color = team_colors[winner];
  panel::clear();

  constexpr int sweep_ms = 350;
  if (t < sweep_ms) {
    const int pos = t * (panel::width + 12) / sweep_ms;
    for (int i = 0; i < 12; i++) {
      const int col = pos - i;
      const int x = winner == 0 ? col : panel::width - 1 - col;
      if (x >= 0 && x < panel::width) {
        panel::fill_rect(x, 0, 1, panel::height, scale(color, 1.0f - i / 12.0f));
      }
    }
    return;
  }

  const int st = t - sweep_ms;
  // Pulsing border in the winner's colour.
  const float pulse = 0.55f + 0.45f * std::cos(st / 140.0f);
  const Rgb border = scale(color, pulse);
  panel::fill_rect(0, 0, panel::width, 1, border);
  panel::fill_rect(0, panel::height - 1, panel::width, 1, border);
  panel::fill_rect(0, 0, 1, panel::height, border);
  panel::fill_rect(panel::width - 1, 0, 1, panel::height, border);

  // Score "4-3": pops in (grows from the middle row) during the first 150 ms.
  char a[4], b[4];
  snprintf(a, sizeof(a), "%u", p.games[0]);
  snprintf(b, sizeof(b), "%u", p.games[1]);
  const int grow = st < 150 ? st * score_font.glyph_height / 150 : score_font.glyph_height;
  panel::BlockFont font = score_font;
  font.glyph_height = grow < 7 ? 7 : grow;
  const int y = (panel::height - font.glyph_height) / 2;
  const int dash_w = score_font.glyph_width();
  const int total = panel::measure(font, a) + panel::measure(font, b) + dash_w + 2 * font.gap;
  int x = (panel::width - total) / 2;
  const Rgb a_color = winner == 0 ? white : scale(team_colors[0], 0.6f);
  const Rgb b_color = winner == 1 ? white : scale(team_colors[1], 0.6f);
  panel::draw_text(font, a, x, y, a_color);
  x += panel::measure(font, a) + font.gap;
  panel::draw_text(font, "-", x, y, scale(white, 0.5f));
  x += dash_w + font.gap;
  panel::draw_text(font, b, x, y, b_color);
}

// --- Set: ~5 s ---------------------------------------------------------------
// 0.0-0.8 s  shockwave rings from the centre in the winner's colour
// 0.8-2.6 s  "SET" (or "WIN") in rainbow colours with fireworks behind
// 2.6-5.0 s  the set's final games, winner's in gold, with twinkling stars
void draw_set(const Params &p, int t) {
  const int winner = static_cast<int>(p.winner);
  const Rgb color = team_colors[winner];
  panel::clear();

  if (t < 800) {
    const float r = t / 800.0f * 40.0f;
    for (int ring = 0; ring < 3; ring++) {
      const float rr = r - ring * 7.0f;
      if (rr <= 0) continue;
      for (int i = 0; i < 96; i++) {
        const float a = i / 96.0f * 6.2831853f;
        pixel(static_cast<int>(32 + std::cos(a) * rr), static_cast<int>(16 + std::sin(a) * rr * 0.6f),
              scale(ring == 1 ? white : color, 1.0f - rr / 40.0f));
      }
    }
    return;
  }

  if (t < 2600) {
    const int st = t - 800;
    burst(11, 12, 10, st / 1000.0f, color);
    burst(23, 52, 8, (st - 450) / 1000.0f, gold);
    burst(37, 32, 6, (st - 900) / 1000.0f, color);
    const char *word = p.match_over ? "WIN" : "SET";
    // Each letter in its own hue, cycling through the rainbow.
    int x = (panel::width - panel::measure(big_font, word)) / 2;
    for (int i = 0; word[i]; i++) {
      const char letter[2] = {word[i], '\0'};
      panel::draw_text(big_font, letter, x, 5, hue(st * 0.25f + i * 60.0f));
      x += big_font.glyph_width() + big_font.gap;
    }
    return;
  }

  const int st = t - 2600;
  twinkle(5, st, gold, 18);
  char text[12];
  snprintf(text, sizeof(text), "%u-%u", p.games[0], p.games[1]);
  const int y = (panel::height - big_font.glyph_height) / 2;
  int x = (panel::width - panel::measure(big_font, text)) / 2;
  // Slide in from the winner's side over 250 ms.
  if (st < 250) {
    const int offset = (250 - st) * panel::width / 250;
    x += winner == 0 ? -offset : offset;
  }
  for (int i = 0; text[i]; i++) {
    const char glyph[2] = {text[i], '\0'};
    Rgb c = scale(white, 0.5f);
    if (text[i] != '-') {
      const bool is_a = i < (p.games[0] >= 10 ? 2 : 1);
      const bool won = (is_a && winner == 0) || (!is_a && winner == 1);
      const float shimmer = 0.8f + 0.2f * std::sin(st / 90.0f + i);
      c = won ? scale(gold, shimmer) : scale(team_colors[is_a ? 0 : 1], 0.6f);
    }
    panel::draw_text(big_font, glyph, x, y, c);
    x += big_font.glyph_width() + big_font.gap;
  }
}

}  // namespace

int duration_ms(Kind kind) {
  switch (kind) {
    case Kind::Game: return game_ms;
    case Kind::Set: return set_ms;
    default: return 0;
  }
}

void draw(const Params &params, int t_ms) {
  switch (params.kind) {
    case Kind::Game: draw_game(params, t_ms); break;
    case Kind::Set: draw_set(params, t_ms); break;
    default: break;
  }
}

}  // namespace animations
