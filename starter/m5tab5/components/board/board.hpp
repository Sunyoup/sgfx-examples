#ifndef BOARD_HPP
#define BOARD_HPP

// M5Stack Tab5 (ESP32-P4, 1280x720 MIPI-DSI panel, touch): brings the
// board up with M5Unified and runs the frame loop. Board glue: an
// application does not need to change this component.
//
// The application draws a frame of 640x360 pixels, which is shown at twice
// the size: a frame is drawn in strips of rows into buffers in internal RAM;
// while a strip is drawn, the PPA scales the previous one into the panel's
// framebuffer. With two drawing cores, each strip is taken by whichever
// core is free.

#include <cstddef>
#include <cstdint>

#include "shapoco/gfx2d/graphics2d.hpp"

namespace board {

// The frame the application draws, and how many panel pixels one of its
// pixels covers each way
constexpr int SCREEN_W = 640;
constexpr int SCREEN_H = 360;
constexpr int PANEL_SCALE = 2;

struct Pointer {
  bool down;     // touched now
  int16_t x, y;  // pixels of the 640x360 frame, valid while down
};

// What is held down now
struct Input {
  Pointer pointer;
  uint16_t buttons;  // bits as app::Button; this board has none (always 0)
};

struct App {
  int drawCores;  // 1 or 2
  int stripRows;  // rows per strip, e.g. 30
  // Once, after the board is up (the panel is black until the first frame)
  void (*setup)(int width, int height);
  // Once per frame, on core 0, while nothing is being drawn
  void (*update)(float time, float dt, const Input &input);
  // Rows [y, y + rows) of the screen into g, whose transform maps screen
  // coordinates to the strip. With two drawing cores it runs on both at the
  // same time, with core 0 and 1.
  void (*draw)(shapoco::gfx2d::Graphics2D &g, int y, int rows, int core);
};

// Memory for the lifetime of the program, 16-byte aligned: internal RAM
// (the log tells how much is free when the frame loop starts) or PSRAM.
// Falls back to the other kind when it does not fit; nullptr when neither
// has room.
void *alloc(size_t bytes, bool internal);

// Never returns
[[noreturn]] void run(const App &app);

}  // namespace board

#endif
