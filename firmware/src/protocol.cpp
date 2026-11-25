#include "protocol.hpp"

namespace protocol {

void encode_state(const padel::State &state, const padel::Rules &rules, uint8_t (&out)[state_size]) {
  uint8_t f = 0;
  if (state.tiebreak) f |= flags::tiebreak;
  if (state.finished) f |= flags::finished;
  if (state.server == padel::Team::B) f |= flags::server_b;
  if (state.finished && state.winner == padel::Team::B) f |= flags::winner_b;
  if (rules.golden_point) f |= flags::golden_point;

  out[0] = version;
  out[1] = f;
  out[2] = state.current_set;
  for (int set = 0; set < score::max_sets; set++) {
    out[3 + set] = state.games[0][set];
    out[6 + set] = state.games[1][set];
  }
  out[9] = state.points[0];
  out[10] = state.points[1];
}

bool apply(padel::Match &match, uint8_t command) {
  switch (static_cast<Command>(command)) {
    case Command::PointA:
      match.point(padel::Team::A);
      return true;
    case Command::PointB:
      match.point(padel::Team::B);
      return true;
    case Command::Undo:
      match.undo();
      return true;
    case Command::NewMatch:
      match.reset();
      return true;
  }
  return false;
}

}  // namespace protocol
