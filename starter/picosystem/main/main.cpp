// The entry point on the board: connects the application (../app/) to the
// board glue (../board/). Board-only services of an application (the piezo,
// the RGB LED, the battery level, a clock that something sets) start in
// startServices() below and hand their results to the application through
// functions it declares in app.hpp; the application itself stays free of the
// Pico SDK so that the preview on the PC (../host/) keeps building.

#include <ctime>

#include "app.hpp"
#include "board.hpp"

// Board options an application's config.hpp may choose with a #define. Most
// applications define none of them.
#ifndef APP_CONFIG_ARENA2D_BYTES
// Bytes of each drawing core's 2D arena (see board::App::arena2dBytes). 0:
// the state stack and 16 KB of scratch memory, as the preview has; an
// application short of RAM may give less (about 2 KB are the stack), or a
// negative number for no arena at all.
#define APP_CONFIG_ARENA2D_BYTES 0
#endif
#ifndef APP_CONFIG_BUTTONS_TAP
// 1: while any button is held, Frame::pointer is down (at the center of the
// screen), for applications written for a touch panel that only need a tap.
// Frame::buttons is reported as well.
#define APP_CONFIG_BUTTONS_TAP 0
#endif

namespace {

// app::hooks as the board takes them, copied when app::setup() has returned
board::Hooks hooks = {};

// Called once the board is up (clock, panel, buttons, the log over RTT) and the
// application is set up, on core 0 before the frame loop; board::run() never
// returns, so this is the place. There is no operating system: set up
// timers or interrupts here (add_repeating_timer_ms() etc.) and return at
// once. Core 1 draws when DRAW_CORES is 2.
void startServices() {
  // e.g. set the time zone and the clock (the board has no clock source of
  // its own: until something calls settimeofday(), platform::localTime() is
  // false):
  //   setenv("TZ", "JST-9", 1); tzset();
  //   timeval tv = {secondsSince1970Utc, 0}; settimeofday(&tv, nullptr);
}

}  // namespace

// Before setup() has returned only
void platform::drawFrame() { board::drawFrame(); }

// One kind of RAM on this board: both kinds come from the same heap
void *platform::alloc(size_t bytes, Memory kind) { return board::alloc(bytes, kind == Memory::FAST); }

// The C library's clock counts from 1970-01-01 at power-up (the SDK's
// gettimeofday() is the time since boot plus what settimeofday() set)
bool platform::localTime(std::tm &out) {
  const std::time_t now = std::time(nullptr);
  localtime_r(&now, &out);
  return out.tm_year >= 2024 - 1900;  // false until something has set the clock
}

int main() {
  board::App a = {};
  a.drawCores = app::DRAW_CORES;
  a.stripRows = app::STRIP_ROWS;
  a.setup = [](int width, int height) {
    app::setup(width, height);
    const app::Hooks &h = app::hooks;
    hooks = {h.command, h.present, h.frameRows, h.beginStream, h.drawStream};
    startServices();
  };
  a.update = [](float time, float dt, const board::Input &in) {
    // (no touch panel: the pointer is never down, and never hovers)
    app::Pointer p = {in.pointer.down, in.pointer.x, in.pointer.y, false};
    if (APP_CONFIG_BUTTONS_TAP && in.buttons != 0) {
      p = {true, (int16_t)(board::SCREEN_W / 2), (int16_t)(board::SCREEN_H / 2), false};
    }
    app::update(app::Frame{time, dt, p, in.buttons});
  };
  a.draw = app::draw;
  a.hooks = &hooks;
  a.arena2dBytes = APP_CONFIG_ARENA2D_BYTES;
  board::run(a);
}
