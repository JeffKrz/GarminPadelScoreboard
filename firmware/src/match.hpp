#pragma once

#include <cstdint>

#include "score.hpp"

// Padel scoring: 0/15/30/40, deuce with advantage (or golden point), games,
// 6-game sets with a 7-point tiebreak at 6-6, best of three sets.
// Plain C++ with no hardware dependencies, unit-tested in tests/.
namespace padel {

using score::Team;

constexpr Team other(Team team) {
  return team == Team::A ? Team::B : Team::A;
}

struct Rules {
  bool golden_point = false;  // At 40-40 the next point wins the game.
};

struct State {
  uint8_t games[2][score::max_sets];
  uint8_t current_set;
  uint8_t sets_won[2];
  // Regular game: 0..3 = 0/15/30/40, 4 = advantage. Tiebreak: points won.
  uint8_t points[2];
  bool tiebreak;
  Team server;
  Team tiebreak_first_server;
  // Which player (0 = player 1, 1 = player 2) serves the team's next
  // service game. Teams alternate players each time they serve.
  uint8_t next_player[2];
  // Points played in the current game (or tiebreak): even = serve from the
  // right, odd = from the left.
  uint8_t game_points;
  bool finished;
  Team winner;
};

score::Side serve_side(const State &state, const Rules &rules);

class Match {
 public:
  explicit Match(Rules rules = {}, Team first_server = Team::A);

  void reset(Team first_server = Team::A);
  void point(Team team);  // Ignored once the match is finished.
  bool undo();            // False if there is nothing to undo.
  // Corrections (undoable): the serving team's other player serves, or the
  // other team serves. Teams may pick their serving order each set.
  void swap_server_player();
  void swap_serving_team();

  const State &state() const { return state_; }
  const Rules &rules() const { return rules_; }

 private:
  static constexpr int history_size = 64;

  void push_history();
  void win_game(Team team);

  Rules rules_;
  State state_{};
  // Ring buffer of previous states for undo; the oldest entries drop off.
  State history_[history_size];
  int history_start_ = 0;
  int history_count_ = 0;
};

// Converts the match state into what the panel shows.
score::Display to_display(const State &state, const Rules &rules = {});

}  // namespace padel
