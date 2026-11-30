// Host-side preview: renders every demo score with the real view code and
// writes one PPM per state (64x32, upscaled with a visible LED grid).
//
//   firmware/tools/preview.sh [output-dir]

#include <cstdio>
#include <cstring>
#include <string>

#include "animations.hpp"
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

// Renders an animation as numbered frames <name>_NNN.ppm, every `step_ms`.
bool write_animation(const std::string &out_dir, const std::string &name,
                     const animations::Params &params, int step_ms) {
  const int duration = animations::duration_ms(params.kind);
  for (int t = 0, frame = 0; t < duration; t += step_ms, frame++) {
    animations::draw(params, t);
    char suffix[16];
    snprintf(suffix, sizeof(suffix), "_%03d.ppm", frame);
    if (!write_ppm(out_dir + "/" + name + suffix)) {
      return false;
    }
  }
  printf("%s/%s_*.ppm\n", out_dir.c_str(), name.c_str());
  return true;
}

int main(int argc, char **argv) {
  const std::string out_dir = argc > 1 ? argv[1] : ".";
  constexpr int step_ms = 40;  // 25 fps

  animations::Params game;
  game.kind = animations::Kind::Game;
  game.winner = score::Team::B;
  game.games[0] = 4;
  game.games[1] = 3;
  animations::Params set;
  set.kind = animations::Kind::Set;
  set.winner = score::Team::A;
  set.games[0] = 6;
  set.games[1] = 4;
  if (!write_animation(out_dir, "anim_game", game, step_ms) ||
      !write_animation(out_dir, "anim_set", set, step_ms)) {
    return 1;
  }
  // Glyph sheet: every score-font character at scoreboard size, 4 per frame.
  const char *const sheets[] = {"0123", "4567", "89AD", "SETW", "IN-"};
  constexpr panel::ScoreFont sheet_font{13, 24, 3.2f, 3};
  for (int i = 0; i < 5; i++) {
    panel::clear();
    panel::draw_text(sheet_font, sheets[i], 2, 4, {255, 255, 255});
    const std::string path = out_dir + "/glyphs" + std::to_string(i) + ".ppm";
    if (!write_ppm(path)) {
      return 1;
    }
  }

  for (int i = 0; i < demo::count; i++) {
    scoreboard_view::draw(demo::states[i], i % 2 == 0);
    const std::string path = out_dir + "/state" + std::to_string(i) + ".ppm";
    if (!write_ppm(path)) {
      fprintf(stderr, "cannot write %s\n", path.c_str());
      return 1;
    }
    printf("%s\n", path.c_str());
  }
  return 0;
}
