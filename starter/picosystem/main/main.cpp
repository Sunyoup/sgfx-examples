// The entry point on the board: connects the application (../app/) to the
// board glue (../board/). Board-only services of an application (the piezo,
// the RGB LED, the battery level, a clock that something sets) start in
// startServices() below and hand their results to the application through
// functions it declares in app.hpp; the application itself stays free of the
// Pico SDK so that the preview on the PC (../host/) keeps building.

#include <ctime>

#include "app.hpp"
#include "board.hpp"

namespace {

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
    startServices();
  };
  a.update = [](float time, float dt, const board::Input &in) {
    const board::Pointer &p = in.pointer;
    app::update(app::Frame{time, dt, app::Pointer{p.down, p.x, p.y}, in.buttons});
  };
  a.draw = app::draw;
  board::run(a);
}
