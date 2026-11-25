#include "match.hpp"

#include <cstdio>

namespace padel {
namespace {

constexpr int sets_to_win = 2;
constexpr int games_per_set = 6;
constexpr int tiebreak_points = 7;
constexpr uint8_t forty = 3;
constexpr uint8_t advantage = 4;

int index(Team team) {
  return static_cast<int>(team);
}

}  // namespace

Match::Match(Rules rules, Team first_server) : rules_(rules) {
  reset(first_server);
}

void Match::reset(Team first_server) {
  state_ = State{};
  state_.server = first_server;
  state_.tiebreak_first_server = first_server;
  history_start_ = 0;
  history_count_ = 0;
}

void Match::push_history() {
  const int slot = (history_start_ + history_count_) % history_size;
  history_[slot] = state_;
  if (history_count_ < history_size) {
    history_count_++;
  } else {
    history_start_ = (history_start_ + 1) % history_size;
  }
}

bool Match::undo() {
  if (history_count_ == 0) {
    return false;
  }
  history_count_--;
  state_ = history_[(history_start_ + history_count_) % history_size];
  return true;
}

void Match::point(Team team) {
  if (state_.finished) {
    return;
  }
  push_history();
  state_.game_points++;

  const int t = index(team);
  const int o = index(other(team));
  uint8_t &mine = state_.points[t];
  uint8_t &theirs = state_.points[o];

  if (state_.tiebreak) {
    mine++;
    if (mine >= tiebreak_points && mine - theirs >= 2) {
      win_game(team);
      return;
    }
    // The first tiebreak serve is a single point, then two each, continuing
    // the A1, B1, A2, B2 rotation.
    if ((state_.points[0] + state_.points[1]) % 2 == 1) {
      state_.next_player[index(state_.server)] ^= 1;
      state_.server = other(state_.server);
    }
    return;
  }

  if (mine < forty) {
    mine++;
  } else if (mine == advantage || theirs < forty) {
    win_game(team);
  } else if (theirs == advantage) {
    theirs = forty;  // Back to deuce.
  } else if (rules_.golden_point) {
    win_game(team);  // 40-40, golden point.
  } else {
    mine = advantage;
  }
}

void Match::win_game(Team team) {
  const int t = index(team);
  const int o = index(other(team));
  const int set = state_.current_set;
  const bool was_tiebreak = state_.tiebreak;

  state_.games[t][set]++;
  state_.points[0] = state_.points[1] = 0;
  state_.game_points = 0;
  state_.tiebreak = false;

  // Serve alternates every game, and the team that served switches player
  // for its next service game. After a tiebreak, the team that received
  // first in the tiebreak serves the next game.
  if (was_tiebreak) {
    state_.server = other(state_.tiebreak_first_server);
  } else {
    state_.next_player[index(state_.server)] ^= 1;
    state_.server = other(state_.server);
  }

  const int mine = state_.games[t][set];
  const int theirs = state_.games[o][set];
  const bool set_won = (mine >= games_per_set && mine - theirs >= 2) || mine == games_per_set + 1;

  if (set_won) {
    state_.sets_won[t]++;
    if (state_.sets_won[t] == sets_to_win) {
      state_.finished = true;
      state_.winner = team;
    } else if (state_.current_set + 1 < score::max_sets) {
      state_.current_set++;
    }
  } else if (mine == games_per_set && theirs == games_per_set) {
    state_.tiebreak = true;
    state_.tiebreak_first_server = state_.server;
  }
}

void Match::swap_server_player() {
  if (state_.finished) {
    return;
  }
  push_history();
  state_.next_player[index(state_.server)] ^= 1;
}

void Match::swap_serving_team() {
  if (state_.finished) {
    return;
  }
  push_history();
  state_.server = other(state_.server);
  if (state_.tiebreak && state_.game_points == 0) {
    state_.tiebreak_first_server = state_.server;
  }
}

score::Side serve_side(const State &state, const Rules &rules) {
  if (rules.golden_point && !state.tiebreak && state.points[0] == forty && state.points[1] == forty) {
    return score::Side::Either;
  }
  return state.game_points % 2 == 0 ? score::Side::Right : score::Side::Left;
}

score::Display to_display(const State &state, const Rules &rules) {
  static const char *const regular[] = {"0", "15", "30", "40", "AD"};

  score::Display display{};
  for (int team = 0; team < 2; team++) {
    for (int set = 0; set < score::max_sets; set++) {
      display.games[team][set] = state.games[team][set];
    }
    if (state.finished) {
      display.points[team][0] = '\0';
    } else if (state.tiebreak) {
      snprintf(display.points[team], sizeof(display.points[team]), "%u", state.points[team]);
    } else {
      const uint8_t points = state.points[team] <= 4 ? state.points[team] : 0;
      snprintf(display.points[team], sizeof(display.points[team]), "%s", regular[points]);
    }
  }
  display.current_set = state.current_set;
  display.server = state.server;
  display.server_player = state.finished ? 0 : state.next_player[index(state.server)] + 1;
  display.serve_side = serve_side(state, rules);
  return display;
}

}  // namespace padel
