#pragma once

#include "score.hpp"

namespace scoreboard_view {

// Draws the score into the frame buffer (call panel::present() afterwards).
//
// Team A on the left half, team B on the right, split by a dim divider:
//   +---+---------------------------+--+---------------------------+---+
//   | 1 |  points: 13x24 block      |  |  points: 13x24 block      |   |
//   |   |  digits, team colour      |  |  digits                   |   |
//   |   |                           |  |                           |   |
//   |   games per set (font6)       |  |   games per set (font6)       |
//   +---+---------------------------+--+---------------------------+---+
// The serving player's number (1/2, yellow) sits in the outer strip of the
// serving team: at the top when serving from the right, at the bottom when
// serving from the left, both when the receivers choose (golden point).
// The divider turns blue while the watch is connected.
void draw(const score::Display &score, bool linked = false);

}  // namespace scoreboard_view
