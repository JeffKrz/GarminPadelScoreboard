#pragma once

#include <cstdint>

#include "score.hpp"

// Celebrations shown on the panel when a game or a set ends. Each frame is
// a pure function of the elapsed time, so the main loop can keep polling
// Bluetooth between frames and the host preview can render any frame.
namespace animations {

enum class Kind : uint8_t { None, Game, Set };

struct Params {
  Kind kind = Kind::None;
  score::Team winner = score::Team::A;
  uint8_t games[2] = {0, 0};  // Game: games in the current set; Set: final games of that set.
  bool match_over = false;    // Set animation says "WIN" instead of "SET".
};

int duration_ms(Kind kind);

// Draws the frame at `t_ms` since the start into the frame buffer.
void draw(const Params &params, int t_ms);

}  // namespace animations
