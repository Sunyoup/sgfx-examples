#ifndef BOARD_HPP
#define BOARD_HPP

// Pimoroni PicoSystem (RP2040: two Cortex-M0+ cores, no FPU, 264 KB RAM;
// 240x240 ST7789 panel on SPI; D-pad and A/B/X/Y buttons; no touch): sets
// the clock, brings the panel up and runs the frame loop. Board glue: an
// application does not need to change this directory. A plain Pico SDK
// project: the PicoSystem SDK is not used (its 115 KB frame buffer would
// leave no room for a renderer).
//
// A frame is sent to the panel as a stream of short strips through a ring
// of 6 buffers (shapoco::gfx2d::StripQueue): each drawing core takes the
// next rows of the frame with a free buffer and draws them, and the DMA's
// completion interrupt sends the drawn strips in the order of their rows.
// With two drawing cores, core1 takes strips as well.

#include <cstddef>
#include <cstdint>

#include "shapoco/gfx2d/graphics2d.hpp"
#include "shapoco/gfx2d/strip_queue.hpp"

namespace board {

constexpr int SCREEN_W = 240;
constexpr int SCREEN_H = 240;

struct Pointer {
  bool down;     // touched now; this board has no touch panel (always false)
  int16_t x, y;  // screen pixels, valid while down
};

// What is held down now
struct Input {
  Pointer pointer;
  // Bits as app::Button: UP 1 << 0, DOWN 1 << 1, LEFT 1 << 2, RIGHT 1 << 3,
  // A 1 << 4, B 1 << 5, X 1 << 6, Y 1 << 7
  uint16_t buttons;
};

// The optional entry points of the application (app::Hooks of app.hpp, which
// has their contracts); nullptr: not used
struct Hooks {
  // A line typed on the console the log goes to (RTT through the debug
  // probe), without its line end, between frames
  void (*command)(const char *line);
  // After update(), before the frame's strips are drawn. This board calls
  // it right after update(): update() never overlaps draw() here.
  void (*present)();
  // The rectangle to draw and send in this frame, columns [left, right) of
  // rows [top, bottom); it comes in as the whole screen. The strips are then
  // that narrow, and their transform translates by (-left, -y). An empty
  // rectangle skips the frame's drawing.
  void (*frameRect)(int &left, int &top, int &right, int &bottom);
  // Stream rendering: when beginStream() returns true, drawStream() runs
  // once on every drawing core in place of the draw() calls of the frame
  // (frameRect is then not asked: the renderer begins the frame itself)
  bool (*beginStream)(shapoco::gfx2d::StripQueue &queue);
  void (*drawStream)(shapoco::gfx2d::Graphics2D &g, int core);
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
  // Read once, after setup() has returned (so setup() may fill it in);
  // nullptr: no hooks
  const Hooks *hooks;

  // Options; zero is the default (main.cpp fills them from the APP_CONFIG_*
  // macros an application's config.hpp may define).
  // The arena of each drawing core's 2D context (the state stack, and
  // scratch memory for polygons, rounded rectangles and antialiased
  // shapes), in bytes. 0: the stack and 16 KB of scratch memory, as the
  // preview has, so that what is drawn there is drawn here. Negative: no
  // arena (text, rectangles and images still draw; pushState() does not).
  int arena2dBytes;
};

// Memory for the lifetime of the program, 16-byte aligned, from the heap;
// nullptr when it does not fit. The board has one kind of RAM (no PSRAM),
// so `internal` makes no difference.
void *alloc(size_t bytes, bool internal);

// Draws and sends one whole frame now by calls of App::draw() on the calling
// core, and waits until it has left: for a progress display from inside
// App::setup(). Not for use after setup() has returned.
void drawFrame();

// Never returns
[[noreturn]] void run(const App &app);

}  // namespace board

#endif
