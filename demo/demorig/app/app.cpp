// demorig behind the interface of app.hpp: the demo itself is demorig.cpp
// (the view and the controls) and scene.cpp.
//
// Commands (app::hooks.command: -x of the preview, ?x= of the web page, the
// serial console of a board):
//   view ZOOM [CX CY]   jump to a zoom factor and a scene point at the center
//   aa 0|1              antialiasing off or on

#include "app.hpp"

#include <cstdio>

#include "demorig.hpp"
#include "pointer_events.hpp"

namespace app {

namespace g2 = shapoco::gfx2d;

namespace {

demorig::Demo demo;
PointerEvents pointerEvents;

void command(const char *line) {
  float zoom = 1.0f, cx = demo.width() / 2.0f, cy = demo.height() / 2.0f;
  int on = 0;
  const int n = std::sscanf(line, "view %f %f %f", &zoom, &cx, &cy);
  if (n == 1 || n == 3) {
    demo.setView(zoom, cx, cy);
  } else if (std::sscanf(line, "aa %d", &on) == 1) {
    demo.setAntialias(on != 0);
  } else {
    std::printf("demorig: unknown command: %s\n", line);
  }
}

}  // namespace

void setup(int width, int height) {
  demo.init(width, height, true);
  hooks.command = command;
}

void update(const Frame &frame) {
  const Pointer &p = frame.pointer;
  switch (pointerEvents.next(p)) {
    case PointerEvents::DOWN: demo.pointerDown(p.x, p.y); break;
    case PointerEvents::MOVE: demo.pointerMove(p.x, p.y); break;
    case PointerEvents::UP: demo.pointerUp(); break;
    case PointerEvents::HOVER: demo.pointerHover(p.x, p.y); break;
    case PointerEvents::LEAVE: demo.pointerLeave(); break;
    default: break;
  }
  demo.update(frame.time);
}

void draw(g2::Graphics2D &g, int y, int rows, int core) {
  (void)rows, (void)core;
  g.resetTransform();  // the demo places itself by the first row of the strip
  demo.draw(g, y);
}

}  // namespace app
