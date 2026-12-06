#pragma once

namespace diagnostics {

// Endless loop of static test patterns (blank, single pixel, quadrants,
// halves, checkerboard, colour bars) for checking wiring and panel type.
[[noreturn]] void run();

}  // namespace diagnostics
