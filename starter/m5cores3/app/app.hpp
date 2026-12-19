#ifndef APP_HPP
#define APP_HPP

// The application: everything that is drawn. This directory (app/) uses
// ShapoGFX and the C++ standard library only, so the same code runs on the
// board (main/, components/board/) and in the preview on the PC (host/).
//
// The frame is drawn in strips: a few rows at a time, each sent to the panel
// while the next one is drawn. draw() is therefore called several times per
// frame, each time for other rows; it draws the whole picture in screen
// coordinates and the clipping keeps what belongs to the strip.

#include <cstddef>
#include <cstdint>
#include <ctime>

#include "shapoco/gfx2d/graphics2d.hpp"

#include "config.hpp"  // DRAW_CORES, STRIP_ROWS: the choices that depend on the board

namespace app {

struct Pointer {
  bool down;     // touched now
  int16_t x, y;  // in screen pixels, valid while down
};

// Bits of Frame::buttons. A board reports the ones it has (see its
// AGENTS.md); the others stay 0.
enum Button : uint16_t {
  BUTTON_UP = 1 << 0,
  BUTTON_DOWN = 1 << 1,
  BUTTON_LEFT = 1 << 2,
  BUTTON_RIGHT = 1 << 3,
  BUTTON_A = 1 << 4,
  BUTTON_B = 1 << 5,
  BUTTON_X = 1 << 6,
  BUTTON_Y = 1 << 7,
};

struct Frame {
  float time;        // seconds since the start
  float dt;          // seconds since the previous update() (0 at the first)
  Pointer pointer;   // the touch panel, if the board has one
  uint16_t buttons;  // held now: a combination of Button
};

// Once at start-up, for a screen of width x height pixels
void setup(int width, int height);

// Once per frame, before the strips of the frame are drawn
void update(const Frame &frame);

// Draw the screen rows [y, y + rows) into g. The context comes with its
// transform set so that the drawing calls take screen coordinates, with an
// arena for pushState(), and with its state otherwise as draw() left it
// last time on this core.
void draw(shapoco::gfx2d::Graphics2D &g, int y, int rows, int core);

}  // namespace app

// What the application may ask of the platform it runs on
namespace platform {

enum class Memory {
  FAST,   // the fastest RAM: renderer arenas, anything read every frame
  LARGE,  // where there is the most room (PSRAM on boards that have it,
          // slower): off-screen pictures, tables
};

// Memory for the lifetime of the program, 16-byte aligned; nullptr if it
// does not fit. Call from app::setup(), not per frame. A board without a
// second kind of memory gives the same for both.
void *alloc(size_t bytes, Memory kind);

// The local date and time; false while the clock has not been set (on the
// board: until main/ has set it, from the network or an RTC if there is
// one). Use this and
// not std::time(), so that the preview can show any moment (-c).
bool localTime(std::tm &out);

}  // namespace platform

#endif
