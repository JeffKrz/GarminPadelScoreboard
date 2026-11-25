// Host-side preview: renders every demo score with the real view code and
// writes one PPM per state (64x32, upscaled with a visible LED grid).
//
//   firmware/tools/preview.sh [output-dir]

#include <cstdio>
#include <cstring>
#include <string>

#include "demo_states.hpp"
#include "panel.hpp"
#include "scoreboard_view.hpp"

namespace panel {
namespace {
Rgb pixels[height][width];
}

void init() {}

void clear(Rgb color) {
  for (auto &row : pixels) {
    for (auto &pixel : row) {
      pixel = color;
    }
  }
}

void fill_rect(int x, int y, int w, int h, Rgb color) {
  for (int py = y; py < y + h; py++) {
    for (int px = x; px < x + w; px++) {
      if (px >= 0 && px < width && py >= 0 && py < height) {
        pixels[py][px] = color;
      }
    }
  }
}

void present() {}

}  // namespace panel

namespace {

constexpr int scale = 10;  // Each LED becomes a 10x10 block with a 1px gap.

bool write_ppm(const std::string &path) {
  FILE *file = fopen(path.c_str(), "wb");
  if (!file) {
    return false;
  }
  fprintf(file, "P6\n%d %d\n255\n", panel::width * scale, panel::height * scale);
  for (int y = 0; y < panel::height * scale; y++) {
    for (int x = 0; x < panel::width * scale; x++) {
      const bool gap = x % scale == scale - 1 || y % scale == scale - 1;
      const panel::Rgb pixel = gap ? panel::Rgb{20, 20, 20} : panel::pixels[y / scale][x / scale];
      fputc(pixel.r, file);
      fputc(pixel.g, file);
      fputc(pixel.b, file);
    }
  }
  return fclose(file) == 0;
}

}  // namespace

int main(int argc, char **argv) {
  const std::string out_dir = argc > 1 ? argv[1] : ".";
  for (int i = 0; i < demo::count; i++) {
    scoreboard_view::draw(demo::states[i]);
    const std::string path = out_dir + "/state" + std::to_string(i) + ".ppm";
    if (!write_ppm(path)) {
      fprintf(stderr, "cannot write %s\n", path.c_str());
      return 1;
    }
    printf("%s\n", path.c_str());
  }
  return 0;
}
