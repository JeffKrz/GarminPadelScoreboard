#pragma once

#include "score.hpp"

namespace scoreboard_view {

// Draws the score into the frame buffer (call panel::present() afterwards).
//
// Each team gets one 16px row:
//   |stripe|serve dot| games per set (font8) |   points (font8 x2) |
void draw(const score::Display &score);

}  // namespace scoreboard_view
