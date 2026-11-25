#include "scoreboard_view.hpp"

#include <cstdio>
#include <string_view>

#include "panel.hpp"

namespace scoreboard_view {
namespace {

// Columns 31 and 32 hold the divider, leaving 31px for each team: a 3px
// strip at the outer edge for the serving player, a 1px gap, and 27px for
// the points.
constexpr int half_width = 31;
constexpr int half_left[2] = {0, panel::width - half_width};
constexpr int divider_x = half_width;
constexpr int divider_width = panel::width - 2 * half_width;
constexpr int strip_width = 3;
constexpr int points_width = half_width - strip_width - 1;
constexpr int points_left[2] = {half_left[0] + strip_width + 1, half_left[1]};
constexpr int strip_left[2] = {half_left[0], panel::width - strip_width};

// Two 13px glyphs plus a 1px gap fill the 27px points area; the 3px outer
// columns keep the vertical strokes as thick as the horizontal ones.
constexpr panel::BlockFont points_font{{3, 2, 3, 2, 3}, 24, 1};
static_assert(2 * points_font.glyph_width() + points_font.gap == points_width, "points must fit");
constexpr int points_y = 0;
constexpr int serve_top_y = 0;                                   // serving from the right
constexpr int serve_bottom_y = points_y + points_font.glyph_height - 5;  // from the left
constexpr int games_y = 26;  // font6 is 6px tall: rows 26-31.
constexpr int set_gap = 3;

constexpr panel::Rgb team_colors[2] = {{0, 170, 255}, {255, 110, 0}};
constexpr panel::Rgb divider_color{40, 40, 40};
constexpr panel::Rgb linked_divider_color{0, 40, 160};
constexpr panel::Rgb serve_color{255, 220, 0};
constexpr panel::Rgb current_set_color{255, 255, 255};
constexpr panel::Rgb finished_set_color{90, 90, 90};

void draw_serve(const score::Display &score, int team) {
  if (static_cast<int>(score.server) != team || score.server_player == 0) {
    return;
  }
  const int x = strip_left[team];
  if (score.serve_side != score::Side::Left) {
    panel::draw_tiny_digit(score.server_player, x, serve_top_y, serve_color);
  }
  if (score.serve_side != score::Side::Right) {
    panel::draw_tiny_digit(score.server_player, x, serve_bottom_y, serve_color);
  }
}

void draw_half(const score::Display &score, int team) {
  const std::string_view points(score.points[team]);
  const int width = panel::measure(points_font, points);
  panel::draw_text(points_font, points, points_left[team] + (points_width - width) / 2, points_y,
                   team_colors[team]);

  draw_serve(score, team);

  // Games per set, centred under the points.
  char digits[score::max_sets][4];
  int games_width = 0;
  const int sets = score.current_set + 1;
  for (int set = 0; set < sets; set++) {
    snprintf(digits[set], sizeof(digits[set]), "%u", score.games[team][set]);
    games_width += panel::measure(panel::small, digits[set]) + (set > 0 ? set_gap : 0);
  }
  int x = half_left[team] + (half_width - games_width) / 2;
  for (int set = 0; set < sets; set++) {
    const panel::Rgb color = set == score.current_set ? current_set_color : finished_set_color;
    x += panel::draw_text(panel::small, digits[set], x, games_y, color) + set_gap;
  }
}

}  // namespace

void draw(const score::Display &score, bool linked) {
  panel::clear();
  panel::fill_rect(divider_x, 0, divider_width, panel::height,
                   linked ? linked_divider_color : divider_color);
  draw_half(score, 0);
  draw_half(score, 1);
}

}  // namespace scoreboard_view
