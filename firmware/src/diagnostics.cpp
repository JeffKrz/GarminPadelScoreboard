#include "diagnostics.hpp"

#include <cstdio>

#include "panel.hpp"
#include "pico/stdlib.h"

namespace diagnostics {
namespace {

constexpr panel::Rgb white{255, 255, 255};

void show_rect(const char *name, int x, int y, int w, int h) {
  printf("diagnostics: %s\n", name);
  panel::clear();
  if (w > 0 && h > 0) {
    panel::fill_rect(x, y, w, h, white);
  }
  panel::present();
  sleep_ms(3000);
}

void show_checkerboard() {
  printf("diagnostics: checkerboard\n");
  panel::clear();
  for (int y = 0; y < panel::height; y++) {
    for (int x = (y % 2); x < panel::width; x += 2) {
      panel::fill_rect(x, y, 1, 1, white);
    }
  }
  panel::present();
  sleep_ms(3000);
}

// Red, green, blue, white columns: catches swapped colour channels.
void show_color_bars() {
  printf("diagnostics: colour bars R G B W\n");
  constexpr panel::Rgb bars[] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, white};
  constexpr int bar_width = panel::width / 4;
  panel::clear();
  for (int i = 0; i < 4; i++) {
    panel::fill_rect(i * bar_width, 0, bar_width, panel::height, bars[i]);
  }
  panel::present();
  sleep_ms(3000);
}

}  // namespace

void run() {
  while (true) {
    show_rect("black", 0, 0, 0, 0);
    show_rect("top-left pixel", 0, 0, 1, 1);
    show_rect("top-left quadrant", 0, 0, panel::width / 4, panel::height / 2);
    show_rect("left half", 0, 0, panel::width / 2, panel::height);
    show_rect("right half", panel::width / 2, 0, panel::width / 2, panel::height);
    show_checkerboard();
    show_color_bars();
  }
}

}  // namespace diagnostics
