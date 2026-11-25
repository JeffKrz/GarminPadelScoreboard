#pragma once

#include "score.hpp"

namespace scoreboard_view {

// Draws the score into the frame buffer (call panel::present() afterwards).
//
// Team A on the left half, team B on the right, split by a dim divider:
//   +-------------------------------+--+-------------------------------+
//   |  points: 15x24 block digits   |  |  points: 15x24 block digits   |
//   |  in the team colour           |  |                               |
//   | • games per set (font6)       |  |   games per set (font6)       |
//   +-------------------------------+--+-------------------------------+
// The yellow dot marks the serving team.
void draw(const score::Display &score);

}  // namespace scoreboard_view
