#include <cstdio>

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

Button button_a(Interstate75::A, Polarity::ACTIVE_LOW, 0);
Button button_b(Interstate75::B, Polarity::ACTIVE_LOW, 0);

padel::Match match;
bool score_changed = true;

void on_command(uint8_t command) {
  if (protocol::apply(match, command)) {
    score_changed = true;
  }
}

void publish() {
  uint8_t state[protocol::state_size];
  protocol::encode_state(match.state(), match.rules(), state);
  ble_link::publish_state(state, sizeof(state));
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
  while (true) {
    ble_link::poll();

    // Buttons on the board score directly (handy without the watch).
    if (button_a.read()) {
      on_command(static_cast<uint8_t>(protocol::Command::PointA));
    }
    if (button_b.read()) {
      on_command(static_cast<uint8_t>(protocol::Command::PointB));
    }

    const bool linked = ble_link::connected();
    if (score_changed || linked != was_linked) {
      if (score_changed) {
        publish();
      }
      score_changed = false;
      was_linked = linked;
      scoreboard_view::draw(padel::to_display(match.state()), linked);
      panel::present();
    }
    sleep_ms(2);
  }
}
