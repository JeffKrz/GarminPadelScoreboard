#pragma once

#include "score.hpp"

// Sample scores for checking the layout (buttons A/B on the board, and the
// host preview) until the scoring logic and the watch link exist.
namespace demo {

inline const score::Display states[] = {
    {{{0, 0, 0}, {0, 0, 0}}, 0, {"0", "0"}, score::Team::A},
    {{{2, 0, 0}, {1, 0, 0}}, 0, {"15", "30"}, score::Team::B},
    {{{5, 0, 0}, {4, 0, 0}}, 0, {"40", "40"}, score::Team::A},
    {{{6, 3, 0}, {4, 5, 0}}, 1, {"AD", "40"}, score::Team::B},
    {{{6, 4, 6}, {4, 6, 6}}, 2, {"10", "9"}, score::Team::A},
};
constexpr int count = sizeof(states) / sizeof(states[0]);

}  // namespace demo
