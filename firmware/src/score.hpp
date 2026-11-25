#pragma once

#include <cstdint>

// What the panel shows. The padel scoring rules (deuce / golden point,
// tiebreak, sets) will live in their own plain-C++ module that produces this,
// so they can be unit-tested on a PC and shared with the watch protocol.
namespace score {

constexpr int max_sets = 3;

enum class Team : uint8_t { A = 0, B = 1 };

struct Display {
  uint8_t games[2][max_sets];  // [team][set]
  uint8_t current_set;         // Index of the set being played (0..max_sets-1).
  char points[2][4];           // "0", "15", "30", "40", "AD", or tiebreak points.
  Team server;
};

}  // namespace score
