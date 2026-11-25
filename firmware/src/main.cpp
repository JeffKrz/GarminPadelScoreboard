#include <cstdio>

#include "animations.hpp"
#include "ble_link.hpp"
#include "diagnostics.hpp"
#include "libraries/interstate75/interstate75.hpp"
#include "match.hpp"
#include "panel.hpp"
#include "pico/stdlib.h"
#include "protocol.hpp"
#include "scoreboard_view.hpp"

using namespace pimoroni;

namespace {

constexpr int frame_ms = 33;  // ~30 fps while animating

Button button_a(Interstate75::A, Polarity::ACTIVE_LOW, 0);
Button button_b(Interstate75::B, Polarity::ACTIVE_LOW, 0);

padel::Match match;
bool score_changed = true;

animations::Params animation;
absolute_time_t animation_start;
absolute_time_t next_frame;

// Picks the celebration for a point that ended a game or a set.
void celebrate(const padel::State &before, const padel::State &after) {
  const int set = before.current_set;
  const bool set_won = after.sets_won[0] != before.sets_won[0] || after.sets_won[1] != before.sets_won[1];
  const bool game_won = after.games[0][set] != before.games[0][set] || after.games[1][set] != before.games[1][set];
  if (!game_won) {
    return;
  }
  animation = {};
  animation.kind = set_won ? animations::Kind::Set : animations::Kind::Game;
  animation.winner = after.games[0][set] != before.games[0][set] ? padel::Team::A : padel::Team::B;
  animation.games[0] = after.games[0][set];
  animation.games[1] = after.games[1][set];
  animation.match_over = after.finished;
  animation_start = get_absolute_time();
  next_frame = animation_start;
}

void on_command(uint8_t command) {
  const padel::State before = match.state();
  if (!protocol::apply(match, command)) {
    return;
  }
  score_changed = true;
  // Any new command ends a running celebration; points may start a new one.
  animation.kind = animations::Kind::None;
  if (command == static_cast<uint8_t>(protocol::Command::PointA) ||
      command == static_cast<uint8_t>(protocol::Command::PointB)) {
    celebrate(before, match.state());
  }
}

void publish() {
  uint8_t state[protocol::state_size];
  protocol::encode_state(match.state(), match.rules(), state);
  ble_link::publish_state(state, sizeof(state));
}

// Draws the next animation frame when it is due. Returns false once the
// animation is over (or none is running).
bool animate() {
  if (animation.kind == animations::Kind::None) {
    return false;
  }
  const int elapsed = static_cast<int>(absolute_time_diff_us(animation_start, get_absolute_time()) / 1000);
  if (elapsed >= animations::duration_ms(animation.kind)) {
    animation.kind = animations::Kind::None;
    return false;
  }
  if (absolute_time_diff_us(next_frame, get_absolute_time()) >= 0) {
    animations::draw(animation, elapsed);
    panel::present();
    next_frame = delayed_by_ms(next_frame, frame_ms);
  }
  return true;
}

}  // namespace

int main() {
  stdio_init_all();
  panel::init();  // Before the radio: Hub75 claims PIO0 SM 0 and 1 first.

  // Hold button A while powering up to run the panel test patterns.
  if (button_a.raw()) {
    diagnostics::run();
  }

  printf("padel-scoreboard: started\n");
  if (!ble_link::init(on_command)) {
    printf("padel-scoreboard: running without Bluetooth\n");
  }

  bool was_linked = false;
  bool was_animating = false;
  while (true) {
    ble_link::poll();

    // Buttons on the board score directly (handy without the watch).
    if (button_a.read()) {
      on_command(static_cast<uint8_t>(protocol::Command::PointA));
    }
    if (button_b.read()) {
      on_command(static_cast<uint8_t>(protocol::Command::PointB));
    }

    if (score_changed) {
      publish();  // The watch gets the new score right away, even mid-animation.
    }

    const bool animating = animate();
    const bool linked = ble_link::connected();
    if (!animating && (score_changed || linked != was_linked || was_animating)) {
      scoreboard_view::draw(padel::to_display(match.state(), match.rules()), linked);
      panel::present();
      was_linked = linked;
    }
    score_changed = false;
    was_animating = animating;
    sleep_ms(2);
  }
}
