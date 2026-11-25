#include "scoreboard_view.hpp"

#include <cstdio>
#include <string_view>

#include "panel.hpp"

namespace scoreboard_view {
namespace {

constexpr int row_height = panel::height / 2;
constexpr int games_x = 6;
constexpr int set_column_width = 7;

constexpr panel::Rgb team_colors[2] = {{0, 110, 255}, {255, 90, 0}};
constexpr panel::Rgb serve_color{255, 220, 0};
constexpr panel::Rgb current_set_color{255, 255, 255};
constexpr panel::Rgb finished_set_color{90, 90, 90};
constexpr panel::Rgb points_color{0, 230, 80};

void draw_row(const score::Display &score, int team) {
  const int top = team * row_height;

  panel::fill_rect(0, top, 2, row_height - 1, team_colors[team]);

  if (static_cast<int>(score.server) == team) {
    panel::fill_rect(3, top + 7, 2, 2, serve_color);
  }

  char digits[4];
  for (int set = 0; set <= score.current_set && set < score::max_sets; set++) {
    snprintf(digits, sizeof(digits), "%u", score.games[team][set]);
    const panel::Rgb color = set == score.current_set ? current_set_color : finished_set_color;
    panel::draw_text(panel::normal, digits, games_x + set * set_column_width,
                     top + (row_height - panel::normal.height) / 2, color);
  }

  // Right-aligned points; fall back to the normal font if large won't fit.
  const std::string_view points(score.points[team]);
  const int games_end = games_x + score::max_sets * set_column_width;
  const panel::Font *font = &panel::large;
  if (panel::width - panel::measure(*font, points) < games_end) {
    font = &panel::normal;
  }
  const int x = panel::width - panel::measure(*font, points);
  panel::draw_text(*font, points, x, top + (row_height - font->height) / 2, points_color);
}

}  // namespace

void draw(const score::Display &score) {
  panel::clear();
  draw_row(score, 0);
  draw_row(score, 1);
}

}  // namespace scoreboard_view
