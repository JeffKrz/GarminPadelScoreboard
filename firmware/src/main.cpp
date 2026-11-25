#include <cstdio>

#include "diagnostics.hpp"
#include "libraries/interstate75/interstate75.hpp"
#include "panel.hpp"
#include "pico/stdlib.h"
#include "score.hpp"
#include "scoreboard_view.hpp"

using namespace pimoroni;

namespace {

Button button_a(Interstate75::A, Polarity::ACTIVE_LOW, 0);
Button button_b(Interstate75::B, Polarity::ACTIVE_LOW, 0);

// Sample states to check the layout until the scoring logic and the watch
// link exist. Button A steps forward, button B steps back.
const score::Display demo_states[] = {
    {{{0, 0, 0}, {0, 0, 0}}, 0, {"0", "0"}, score::Team::A},
    {{{2, 0, 0}, {1, 0, 0}}, 0, {"15", "30"}, score::Team::B},
    {{{5, 0, 0}, {4, 0, 0}}, 0, {"40", "40"}, score::Team::A},
    {{{6, 3, 0}, {4, 5, 0}}, 1, {"AD", "40"}, score::Team::B},
    {{{6, 4, 6}, {4, 6, 6}}, 2, {"10", "9"}, score::Team::A},
};
constexpr int demo_count = sizeof(demo_states) / sizeof(demo_states[0]);

}  // namespace

int main() {
  stdio_init_all();
  panel::init();

  // Hold button A while powering up to run the panel test patterns.
  if (button_a.raw()) {
    diagnostics::run();
  }

  printf("padel-scoreboard: started\n");

  int state = 0;
  scoreboard_view::draw(demo_states[state]);
  panel::present();

  while (true) {
    const bool next = button_a.read();
    const bool previous = button_b.read();
    if (next || previous) {
      state = (state + (next ? 1 : demo_count - 1)) % demo_count;
      printf("demo state %d\n", state);
      scoreboard_view::draw(demo_states[state]);
      panel::present();
    }
    sleep_ms(10);
  }
}
