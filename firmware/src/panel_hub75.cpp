#include "libraries/interstate75/interstate75.hpp"
#include "libraries/pico_graphics/pico_graphics.hpp"
#include "panel.hpp"

using namespace pimoroni;

namespace panel {
namespace {

Hub75 hub75(width, height, nullptr, PANEL_GENERIC, false);
PicoGraphics_PenRGB888 graphics(width, height, nullptr);

void __isr dma_complete() {
  hub75.dma_complete();
}

}  // namespace

void init() {
  hub75.start(dma_complete);
  clear();
  present();
}

void clear(Rgb color) {
  graphics.set_pen(color.r, color.g, color.b);
  graphics.clear();
}

void fill_rect(int x, int y, int w, int h, Rgb color) {
  graphics.set_pen(color.r, color.g, color.b);
  graphics.rectangle(Rect(x, y, w, h));
}

void present() {
  hub75.update(&graphics);
}

}  // namespace panel
