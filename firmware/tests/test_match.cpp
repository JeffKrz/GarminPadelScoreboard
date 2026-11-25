// Host unit tests for the scoring rules and the BLE state encoding.
//   firmware/tests/run.sh

#include <cstdio>
#include <cstring>
#include <string>

#include "match.hpp"
#include "protocol.hpp"

using padel::Match;
using padel::Team;

namespace {

int failures = 0;
int checks = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    checks++;                                                           \
    if (!(cond)) {                                                      \
      failures++;                                                       \
      printf("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);   \
    }                                                                   \
  } while (0)

#define CHECK_POINTS(match, a, b)                                       \
  do {                                                                  \
    const score::Display d = padel::to_display((match).state());        \
    checks++;                                                           \
    if (std::string(d.points[0]) != (a) || std::string(d.points[1]) != (b)) { \
      failures++;                                                       \
      printf("%s:%d: points %s-%s, expected %s-%s\n", __FILE__, __LINE__, \
             d.points[0], d.points[1], a, b);                           \
    }                                                                   \
  } while (0)

void points(Match &match, Team team, int count) {
  for (int i = 0; i < count; i++) {
    match.point(team);
  }
}

void game(Match &match, Team team) {
  points(match, team, 4);
}

void games(Match &match, Team team, int count) {
  for (int i = 0; i < count; i++) {
    game(match, team);
  }
}

void test_regular_game() {
  Match m;
  CHECK_POINTS(m, "0", "0");
  m.point(Team::A);
  CHECK_POINTS(m, "15", "0");
  m.point(Team::B);
  m.point(Team::A);
  CHECK_POINTS(m, "30", "15");
  m.point(Team::A);
  CHECK_POINTS(m, "40", "15");
  m.point(Team::A);
  CHECK_POINTS(m, "0", "0");
  CHECK(m.state().games[0][0] == 1);
  CHECK(m.state().games[1][0] == 0);
}

void test_deuce_and_advantage() {
  Match m;
  points(m, Team::A, 3);
  points(m, Team::B, 3);
  CHECK_POINTS(m, "40", "40");
  m.point(Team::B);
  CHECK_POINTS(m, "40", "AD");
  m.point(Team::A);
  CHECK_POINTS(m, "40", "40");
  m.point(Team::A);
  CHECK_POINTS(m, "AD", "40");
  m.point(Team::A);
  CHECK_POINTS(m, "0", "0");
  CHECK(m.state().games[0][0] == 1);
}

void test_golden_point() {
  Match m(padel::Rules{true});
  points(m, Team::A, 3);
  points(m, Team::B, 3);
  m.point(Team::B);
  CHECK(m.state().games[1][0] == 1);
  CHECK_POINTS(m, "0", "0");
}

void test_server_alternates_each_game() {
  Match m;
  CHECK(m.state().server == Team::A);
  game(m, Team::B);
  CHECK(m.state().server == Team::B);
  game(m, Team::B);
  CHECK(m.state().server == Team::A);
}

void test_set_win_6_4_and_7_5() {
  Match m;
  for (int i = 0; i < 4; i++) {
    game(m, Team::A);
    game(m, Team::B);
  }
  games(m, Team::A, 2);  // 6-4
  CHECK(m.state().sets_won[0] == 1);
  CHECK(m.state().current_set == 1);

  games(m, Team::A, 5);
  games(m, Team::B, 5);  // 5-5
  game(m, Team::A);      // 6-5: not yet
  CHECK(m.state().current_set == 1);
  game(m, Team::A);      // 7-5
  CHECK(m.state().finished);
  CHECK(m.state().winner == Team::A);
  CHECK(m.state().games[0][1] == 7);
}

void test_tiebreak() {
  Match m;
  games(m, Team::A, 5);
  games(m, Team::B, 5);
  game(m, Team::A);
  game(m, Team::B);  // 6-6
  CHECK(m.state().tiebreak);
  const Team first = m.state().server;
  CHECK(first == m.state().tiebreak_first_server);

  m.point(Team::A);  // 1-0: serve changes after the first point
  CHECK(m.state().server == padel::other(first));
  CHECK_POINTS(m, "1", "0");
  m.point(Team::A);  // 2-0: same server
  CHECK(m.state().server == padel::other(first));
  m.point(Team::B);  // 2-1: serve changes
  CHECK(m.state().server == first);

  points(m, Team::B, 5);  // 2-6
  points(m, Team::A, 4);  // 6-6
  CHECK(m.state().tiebreak);
  m.point(Team::A);       // 7-6: needs two clear
  CHECK(m.state().tiebreak);
  m.point(Team::A);       // 8-6
  CHECK(!m.state().tiebreak);
  CHECK(m.state().games[0][0] == 7);
  CHECK(m.state().games[1][0] == 6);
  CHECK(m.state().sets_won[0] == 1);
  CHECK(m.state().server == padel::other(first));  // Receiver of the first tiebreak point serves.
}

void test_three_sets_and_finish() {
  Match m;
  games(m, Team::A, 6);
  games(m, Team::B, 6);
  CHECK(m.state().current_set == 2);
  CHECK(!m.state().finished);
  games(m, Team::B, 6);
  CHECK(m.state().finished);
  CHECK(m.state().winner == Team::B);
  CHECK(m.state().current_set == 2);

  const padel::State before = m.state();
  m.point(Team::A);  // Ignored after the match.
  CHECK(std::memcmp(&before, &m.state(), sizeof(before)) == 0);
  const score::Display d = padel::to_display(m.state());
  CHECK(d.points[0][0] == '\0' && d.points[1][0] == '\0');
}

void test_undo() {
  Match m;
  CHECK(!m.undo());
  m.point(Team::A);
  m.point(Team::B);
  CHECK(m.undo());
  CHECK_POINTS(m, "15", "0");
  points(m, Team::A, 3);  // 30, 40, game
  CHECK(m.state().games[0][0] == 1);
  CHECK(m.undo());
  CHECK(m.state().games[0][0] == 0);
  CHECK_POINTS(m, "40", "0");

  // History is bounded: undo works for the most recent 64 points only.
  Match long_match;
  for (int i = 0; i < 50; i++) {  // Endless deuce: 100 points, match never ends.
    long_match.point(Team::A);
    long_match.point(Team::B);
  }
  int undone = 0;
  while (long_match.undo()) {
    undone++;
  }
  CHECK(undone == 64);
}

struct Serve {
  Team team;
  int player;
  score::Side side;
};

Serve serve_of(const Match &m) {
  const score::Display d = padel::to_display(m.state(), m.rules());
  return {d.server, d.server_player, d.serve_side};
}

bool serves(const Match &m, Team team, int player, score::Side side) {
  const Serve s = serve_of(m);
  return s.team == team && s.player == player && s.side == side;
}

void test_serve_rotation_and_side() {
  using score::Side;
  Match m;
  CHECK(serves(m, Team::A, 1, Side::Right));
  m.point(Team::A);
  CHECK(serves(m, Team::A, 1, Side::Left));
  m.point(Team::B);
  CHECK(serves(m, Team::A, 1, Side::Right));
  points(m, Team::A, 3);   // 30-15, 40-15, game A: B1 serves, from the right
  CHECK(serves(m, Team::B, 1, Side::Right));
  game(m, Team::B);        // A2
  CHECK(serves(m, Team::A, 2, Side::Right));
  game(m, Team::A);        // B2
  CHECK(serves(m, Team::B, 2, Side::Right));
  game(m, Team::A);        // back to A1
  CHECK(serves(m, Team::A, 1, Side::Right));

  // Deuce and advantage keep alternating sides.
  points(m, Team::A, 3);
  points(m, Team::B, 3);   // 40-40 after 6 points: right
  CHECK(serves(m, Team::A, 1, Side::Right));
  m.point(Team::A);        // AD after 7: left
  CHECK(serves(m, Team::A, 1, Side::Left));
  m.point(Team::B);        // deuce after 8: right
  CHECK(serves(m, Team::A, 1, Side::Right));
}

void test_golden_point_receiver_chooses() {
  Match m(padel::Rules{true});
  points(m, Team::A, 3);
  points(m, Team::B, 3);
  CHECK(serve_of(m).side == score::Side::Either);
}

void test_tiebreak_rotation() {
  using score::Side;
  Match m;
  for (int i = 0; i < 6; i++) {
    game(m, Team::A);
    game(m, Team::B);
  }  // 6-6; 12 games played, so the rotation is back to A1
  CHECK(m.state().tiebreak);
  CHECK(serves(m, Team::A, 1, Side::Right));  // one point
  m.point(Team::A);
  CHECK(serves(m, Team::B, 1, Side::Left));   // two points: left, right
  m.point(Team::A);
  CHECK(serves(m, Team::B, 1, Side::Right));
  m.point(Team::B);
  CHECK(serves(m, Team::A, 2, Side::Left));   // A2: left, right
  m.point(Team::B);
  CHECK(serves(m, Team::A, 2, Side::Right));
  m.point(Team::A);
  CHECK(serves(m, Team::B, 2, Side::Left));   // then B2
}

void test_serve_corrections() {
  using score::Side;
  Match m;
  m.swap_serving_team();
  CHECK(serves(m, Team::B, 1, Side::Right));
  m.swap_server_player();
  CHECK(serves(m, Team::B, 2, Side::Right));
  game(m, Team::B);        // A1 next, B's following service game is B1
  CHECK(serves(m, Team::A, 1, Side::Right));
  game(m, Team::A);
  CHECK(serves(m, Team::B, 1, Side::Right));
  CHECK(m.undo());                             // undo the game-winning point
  CHECK(serves(m, Team::A, 1, Side::Left));    // 40-0 after 3 points: left
  for (int i = 0; i < 3 + 4; i++) {
    CHECK(m.undo());                           // back to the start of game 1
  }
  CHECK(serves(m, Team::B, 2, Side::Right));
  CHECK(m.undo());                             // undo the player swap
  CHECK(serves(m, Team::B, 1, Side::Right));
  CHECK(m.undo());                             // undo the team swap
  CHECK(serves(m, Team::A, 1, Side::Right));
  CHECK(!m.undo());
}

void test_protocol() {
  Match m(padel::Rules{true});
  games(m, Team::A, 6);
  game(m, Team::B);
  points(m, Team::B, 2);
  m.point(Team::A);

  uint8_t out[protocol::state_size];
  protocol::encode_state(m.state(), m.rules(), out);
  CHECK(out[0] == 2);
  CHECK(out[2] == 1);                                   // second set
  CHECK(out[3] == 6 && out[4] == 0 && out[5] == 0);     // team A games
  CHECK(out[6] == 0 && out[7] == 1 && out[8] == 0);     // team B games
  CHECK(out[9] == 1 && out[10] == 2);                   // 15-30
  CHECK(out[1] & protocol::flags::golden_point);
  CHECK(!(out[1] & protocol::flags::tiebreak));
  CHECK(((out[1] & protocol::flags::server_b) != 0) == (m.state().server == Team::B));
  CHECK(out[12] == 0x10);                               // A won one set
  CHECK((out[11] & protocol::serve::left) != 0);        // 3 points played

  CHECK(protocol::apply(m, 0x03));  // undo
  CHECK_POINTS(m, "0", "30");
  CHECK(protocol::apply(m, 0x01));
  CHECK(protocol::apply(m, 0x02));
  CHECK_POINTS(m, "15", "40");
  CHECK(!protocol::apply(m, 0x7f));
  CHECK(protocol::apply(m, 0x05));  // other player serves
  CHECK(protocol::apply(m, 0x06));  // other team serves
  CHECK(protocol::apply(m, 0x04));  // new match
  CHECK(m.state().games[0][0] == 0);
  CHECK(!m.undo());
}

}  // namespace

int main() {
  test_regular_game();
  test_deuce_and_advantage();
  test_golden_point();
  test_server_alternates_each_game();
  test_set_win_6_4_and_7_5();
  test_tiebreak();
  test_three_sets_and_finish();
  test_undo();
  test_serve_rotation_and_side();
  test_golden_point_receiver_chooses();
  test_tiebreak_rotation();
  test_serve_corrections();
  test_protocol();
  printf("%d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
