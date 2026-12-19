#ifndef BOARD_HPP
#define BOARD_HPP

// M5Stack CoreS3 (ESP32-S3, 320x240 SPI panel, touch): brings the board up
// with M5Unified and runs the frame loop. Board glue: an application does
// not need to change this component.
//
// A frame is drawn in strips of rows into buffers in internal RAM; while a
// strip is drawn, the previous one goes out to the panel by SPI DMA. With
// two drawing cores, each strip is taken by whichever core is free; the
// strips of both go out over the one bus, one after the other.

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
  int stripRows;  // rows per strip, e.g. 20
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
// (scarce on the ESP32-S3; the log tells how much is free when the frame
// loop starts) or PSRAM (8 MB, quad SPI: slow). Falls back to the other
// kind when it does not fit; nullptr when neither has room.
void *alloc(size_t bytes, bool internal);

// Never returns
[[noreturn]] void run(const App &app);

}  // namespace board

#endif
