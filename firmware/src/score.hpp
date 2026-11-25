#pragma once

#include <cstdint>

// What the panel shows. The padel scoring rules (deuce / golden point,
// tiebreak, sets) will live in their own plain-C++ module that produces this,
// so they can be unit-tested on a PC and shared with the watch protocol.
namespace score {

constexpr int max_sets = 3;

enum class Team : uint8_t { A = 0, B = 1 };

// Side of the court the next serve is taken from. Either: golden point at
// 40-40, where the receiving team chooses.
enum class Side : uint8_t { Right, Left, Either };

struct Display {
  uint8_t games[2][max_sets];  // [team][set]
  uint8_t current_set;         // Index of the set being played (0..max_sets-1).
  char points[2][4];           // "0", "15", "30", "40", "AD", or tiebreak points.
  Team server;
  uint8_t server_player;       // 1 or 2; 0 hides the serve indicator.
  Side serve_side;
};

}  // namespace score
