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

  uint8_t s = 0;
  if (state.next_player[static_cast<int>(state.server)] == 1) s |= serve::player_2;
  switch (padel::serve_side(state, rules)) {
    case score::Side::Left: s |= serve::left; break;
    case score::Side::Either: s |= serve::receiver_chooses; break;
    case score::Side::Right: break;
  }
  out[11] = s;
  out[12] = static_cast<uint8_t>((state.sets_won[0] << 4) | (state.sets_won[1] & 0x0f));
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
    case Command::SwapServerPlayer:
      match.swap_server_player();
      return true;
    case Command::SwapServingTeam:
      match.swap_serving_team();
      return true;
  }
  return false;
}

}  // namespace protocol
