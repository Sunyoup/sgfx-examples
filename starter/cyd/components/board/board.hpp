#ifndef BOARD_HPP
#define BOARD_HPP

// Cheap Yellow Display (ESP32-2432S028R: ESP32 without PSRAM, 320x240 SPI
// panel in landscape, resistive touch): brings the panel and the touch
// controller up and runs the frame loop. Board glue: an application does not
// need to change this component.
//
// A frame is drawn in short strips of rows into a ring of buffers in
// internal RAM (shapoco::gfx2d::StripQueue); the strips go out to the panel
// by DMA, in the order of their rows, while the next ones are drawn. With
// two drawing cores, each strip is taken by whichever core is free.
//
// The first start shows a calibration screen (orientation, three crosses to
// tap, color order) before app.setup() is called, and keeps the result in
// NVS; a start with a finger on the screen calibrates again.

#include <cstddef>
#include <cstdint>

#include "shapoco/gfx2d/graphics2d.hpp"

namespace board {

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

struct Pointer {
  bool down;     // touched now
  int16_t x, y;  // screen pixels, valid while down
};

// What is held down now
struct Input {
  Pointer pointer;   // one point (the panel is resistive)
  uint16_t buttons;  // bits as app::Button; this board has none (always 0)
};

struct App {
  int drawCores;  // 1 or 2
  int stripRows;  // rows per strip, e.g. 8
  // Once, after the board is up (the panel is black until the first frame)
  void (*setup)(int width, int height);
  // Once per frame, on core 0, while nothing is being drawn
  void (*update)(float time, float dt, const Input &input);
  // Rows [y, y + rows) of the screen into g, whose transform maps screen
  // coordinates to the strip. With two drawing cores it runs on both at the
  // same time, with core 0 and 1.
  void (*draw)(shapoco::gfx2d::Graphics2D &g, int y, int rows, int core);
};

// Memory for the lifetime of the program, 16-byte aligned; nullptr when it
// does not fit. This board has one kind of RAM, the internal one, and no
// PSRAM: `internal` makes no difference. The free RAM is in a few pieces, so
// a block larger than the largest piece does not fit even when the sum
// would do (board::run() prints both before the first frame).
void *alloc(size_t bytes, bool internal);

// Never returns
[[noreturn]] void run(const App &app);

}  // namespace board

#endif
