#pragma once

#include "score.hpp"

// Sample scores for checking the layout (buttons A/B on the board, and the
// host preview) until the scoring logic and the watch link exist.
namespace demo {

using score::Side;
using score::Team;

inline const score::Display states[] = {
    {{{0, 0, 0}, {0, 0, 0}}, 0, {"0", "0"}, Team::A, 1, Side::Right},
    {{{2, 0, 0}, {1, 0, 0}}, 0, {"15", "30"}, Team::B, 2, Side::Left},
    {{{5, 0, 0}, {4, 0, 0}}, 0, {"40", "40"}, Team::A, 1, Side::Either},
    {{{6, 3, 0}, {4, 5, 0}}, 1, {"AD", "40"}, Team::B, 1, Side::Left},
    {{{6, 4, 6}, {4, 6, 6}}, 2, {"10", "9"}, Team::A, 2, Side::Left},
};
constexpr int count = sizeof(states) / sizeof(states[0]);

}  // namespace demo
