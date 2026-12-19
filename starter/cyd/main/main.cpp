// The entry point on the board: connects the application (../app/) to the
// board glue (../components/board/). Board-only services of an application
// (network, HTTP, SNTP, sensors, storage) start in startServices() below, in
// tasks of their own, and hand their results to the application through
// functions it declares in app.hpp; the application itself stays free of
// ESP-IDF so that the preview on the PC (../host/) keeps building.

#include <ctime>

#include "app.hpp"
#include "board.hpp"

namespace {

// Called once the board is up (panel and touch run, NVS is initialized, a
// calibration that was due is done) and the application is set up; board::run() never returns, so this is the
// place. Create the tasks of the services here and return at once.
void startServices() {
  // e.g. set the time zone, bring the network up, start SNTP, start a task
  // that fetches data and calls a function of app.hpp with it:
  //   setenv("TZ", "JST-9", 1); tzset();
}

}  // namespace

void *platform::alloc(size_t bytes, Memory kind) { return board::alloc(bytes, kind == Memory::FAST); }

bool platform::localTime(std::tm &out) {
  const std::time_t now = std::time(nullptr);
  localtime_r(&now, &out);
  return out.tm_year >= 2024 - 1900;  // false until something has set the clock
}

extern "C" void app_main(void) {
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
