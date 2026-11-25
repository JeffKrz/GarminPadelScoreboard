#include <cstdio>

#include "demo_states.hpp"
#include "diagnostics.hpp"
#include "libraries/interstate75/interstate75.hpp"
#include "panel.hpp"
#include "pico/stdlib.h"
#include "scoreboard_view.hpp"

using namespace pimoroni;

namespace {

Button button_a(Interstate75::A, Polarity::ACTIVE_LOW, 0);
Button button_b(Interstate75::B, Polarity::ACTIVE_LOW, 0);

void show(int state) {
  printf("demo state %d\n", state);
  scoreboard_view::draw(demo::states[state]);
  panel::present();
}

}  // namespace

int main() {
  stdio_init_all();
  panel::init();

  // Hold button A while powering up to run the panel test patterns.
  if (button_a.raw()) {
    diagnostics::run();
  }

  printf("padel-scoreboard: started\n");

  // Button A steps forward through the demo scores, button B steps back.
  int state = 0;
  show(state);
  while (true) {
    const bool next = button_a.read();
    const bool previous = button_b.read();
    if (next || previous) {
      state = (state + (next ? 1 : demo::count - 1)) % demo::count;
      show(state);
    }
    sleep_ms(10);
  }
}
