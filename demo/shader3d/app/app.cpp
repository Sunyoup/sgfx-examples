// shader3d behind the interface of app.hpp: the demo itself is shader3d.cpp.
//
// Commands (app::hooks.command: -x of the preview, ?x= of the web page, the
// serial console of a board):
//   model N      0 cube, 1 sphere, 2 torus
//   shader N     0 to 9, as on the buttons
//   light X,Y,Z  the direction towards the light
//   stats        print the renderer's statistics

#include "app.hpp"

#include <cstdio>
#include <cstring>

#include "pointer_events.hpp"
#include "shader3d.hpp"

namespace app {

namespace g2 = shapoco::gfx2d;

namespace {

shader3d::Demo demo;
bool ready = false;
PointerEvents pointerEvents;

void command(const char *line) {
  int n = 0;
  shader3d::vec3f light;
  if (std::sscanf(line, "model %d", &n) == 1 && n >= 0 && n < shader3d::MODEL_COUNT) {
    demo.select((shader3d::ModelId)n);
  } else if (std::sscanf(line, "shader %d", &n) == 1 && n >= 0 && n < shader3d::SHADER_COUNT) {
    demo.select((shader3d::ShaderId)n);
  } else if (std::sscanf(line, "light %f,%f,%f", &light.x, &light.y, &light.z) == 3) {
    demo.setLight(light);
  } else if (!std::strncmp(line, "stats", 5)) {
    const auto st = demo.stats();
    std::printf("shader3d: pool left %u, arena %u / %u, spans %d / %d, dropped %d + %d\n", (unsigned)demo.poolLeft(),
                (unsigned)st.arenaUsed, (unsigned)st.arenaSize, st.spanPeak, st.spanCapacity, st.triDropped,
                st.spanDropped);
  } else {
    std::printf("shader3d: unknown command: %s\n", line);
  }
}

// The model changes with every frame; the rest only now and then
void frameRect(int &left, int &top, int &right, int &bottom) {
  if (ready) demo.frameRect(left, top, right, bottom);
}

}  // namespace

void setup(int width, int height) {
  void *pool = platform::alloc(POOL_BYTES, platform::Memory::FAST);
  if (pool) demo.addMemory(pool, POOL_BYTES);
#ifdef SHADER3D_POOL2_BYTES
  // A second block, where the RAM is in pieces
  demo.addMemory(platform::alloc(SHADER3D_POOL2_BYTES, platform::Memory::FAST), SHADER3D_POOL2_BYTES);
#endif
  ready = pool && demo.init(width, height, DRAW_CORES);
  if (!ready) {
    std::printf("shader3d: init failed (memory)\n");
    return;
  }
  std::printf("shader3d: pool left %u bytes\n", (unsigned)demo.poolLeft());
  hooks.command = command;
  hooks.frameRect = frameRect;
}

void update(const Frame &frame) {
  if (!ready) return;
  const Pointer &p = frame.pointer;
  switch (pointerEvents.next(p)) {
    case PointerEvents::DOWN: demo.pointerDown(p.x, p.y); break;
    case PointerEvents::MOVE: demo.pointerMove(p.x, p.y); break;
    case PointerEvents::UP: demo.pointerUp(); break;
    default: break;
  }
  demo.update(frame.time);
}

void draw(g2::Graphics2D &g, int y, int rows, int core) {
  (void)rows;
  if (!ready) return;
  // (the transform translates by the strip's first pixel; the demo places
  // itself by that)
  const int x = (int)-g.transform().tx;
  g.resetTransform();
  demo.draw(g, x, y, core);
}

}  // namespace app
