#ifndef BOARD_HPP
#define BOARD_HPP

// Waveshare RP2350-Touch-LCD-2 (RP2350A, 240x320 ST7789T3 panel on SPI used
// in landscape as 320x240, CST816D touch): sets the clocks, brings the panel
// and the touch controller up and runs the frame loop. Board glue: an
// application does not need to change this directory.
//
// A frame is sent to the panel as a stream of short strips through a ring
// of 8 buffers (shapoco::gfx2d::StripQueue): each drawing core takes the
// next rows of the frame with a free buffer and draws them, and the DMA's
// completion interrupt sends the drawn strips in the order of their rows.
// With two drawing cores, core1 takes strips as well.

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
  Pointer pointer;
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

// Memory for the lifetime of the program, 16-byte aligned, from the heap;
// nullptr when it does not fit. The board has one kind of RAM (520 KB, no
// PSRAM), so `internal` makes no difference.
void *alloc(size_t bytes, bool internal);

// Never returns
[[noreturn]] void run(const App &app);

}  // namespace board

#endif
