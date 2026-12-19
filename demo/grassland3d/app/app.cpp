// grassland3d behind the interface of app.hpp: the demo itself is
// grassland3d.cpp and the parts of the scene next to it.
//
// Commands (app::hooks.command: -x of the preview, ?x= of the web page, the
// serial console of a board):
//   subject N               every shot of one subject: 0 cubes, 1 tree, 2 rock,
//                           3 flowers, 4 butterflies, 5 landscape, 6 lake
//   camera X,Y,Z,YAW,PITCH  hold the camera there (meters, degrees)
//   tree3d D                trees nearer than D times their scale are geometry
//   stats                   print the renderer's statistics now

#include "app.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <new>

#include "grassland3d.hpp"
#include "pointer_events.hpp"

namespace app {

namespace g2 = shapoco::gfx2d;

namespace {

grassland3d::Demo *demo = nullptr;
bool ready = false;
int screenW = 0, screenH = 0;
float progress = 0.0f;  // of setup(), shown as a gauge
PointerEvents pointerEvents;

// Statistics over LOG_SECONDS
float logSince = 0.0f;
int logFrames = 0;
uint32_t stageUs[grassland3d::Demo::STAGE_COUNT];

uint32_t clockUs() {
  return (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

void printStats() {
  const shapoco::gfx3d::Stats st = demo->renderer().getStats();
  std::printf("grassland3d: %.1f fps | grass %d%%, tris %d (dropped %d), span peak %d/%d (dropped %d), "
              "tri bytes %u/%u\n",
              (double)demo->fps(), (int)(demo->grassDetail() * 100 + 0.5f), st.triCount, st.triDropped, st.spanPeak,
              st.spanCapacity, st.spanDropped, (unsigned)st.triBytes, (unsigned)st.triBytesTotal);
  if (logFrames > 0) {
    std::printf("  update:");
    for (int i = 0; i < grassland3d::Demo::STAGE_COUNT; i++) {
      std::printf(" %s %u", grassland3d::Demo::stageName(i), (unsigned)(stageUs[i] / (uint32_t)logFrames));
      stageUs[i] = 0;
    }
    std::printf("\n");
  }
  logFrames = 0;
}

void command(const char *line) {
  int n = 0;
  float x, y, z, yaw, pitch, d;
  if (std::sscanf(line, "subject %d", &n) == 1) {
    demo->forceSubject(n);
  } else if (std::sscanf(line, "camera %f,%f,%f,%f,%f", &x, &y, &z, &yaw, &pitch) == 5) {
    demo->holdCamera({x, y, z}, yaw * grassland3d::PI / 180.0f, pitch * grassland3d::PI / 180.0f);
  } else if (std::sscanf(line, "tree3d %f", &d) == 1) {
    demo->setTree3dDistance(d);
  } else if (!std::strncmp(line, "stats", 5)) {
    printStats();
  } else {
    std::printf("grassland3d: unknown command: %s\n", line);
  }
}

}  // namespace

void setup(int width, int height) {
  screenW = width, screenH = height;
  const platform::Memory arenaKind = ARENA_FAST ? platform::Memory::FAST : platform::Memory::LARGE;
  // The arenas first, before anything else breaks the memory up; the small
  // things go to the kind of memory the arenas are not in
  void *arena = platform::alloc(ARENA_BYTES, arenaKind);
  void *arena2 = TWO_SCENES ? platform::alloc(ARENA_BYTES, arenaKind) : nullptr;
  void *pool = platform::alloc(grassland3d::Demo::POOL_BYTES, platform::Memory::LARGE);
  void *mem = platform::alloc(sizeof(grassland3d::Demo),
                              ARENA_FAST ? platform::Memory::LARGE : platform::Memory::FAST);
  if (!arena || (TWO_SCENES && !arena2) || !pool || !mem) {
    std::printf("grassland3d: out of memory\n");
    return;
  }
  demo = new (mem) grassland3d::Demo;
  // Tracing the environment map takes seconds on a board: a gauge meanwhile
  // (a frame for every eighth of the way: each one is a whole frame sent)
  demo->setProgress([](float p) {
    if (p < 1.0f && p < progress + 0.125f && progress > 0.0f) return;
    progress = p;
    platform::drawFrame();
  });
  const auto t0 = std::chrono::steady_clock::now();
  if (!demo->init(width, height, pool, grassland3d::Demo::POOL_BYTES, arena, ARENA_BYTES, DRAW_CORES, arena2,
                  TWO_SCENES ? ARENA_BYTES : 0)) {
    std::printf("grassland3d: scene init failed\n");
    return;
  }
  demo->setFrameBudget(FRAME_BUDGET);
  demo->setClock(clockUs);
  std::printf("grassland3d: scene ready in %d ms, pool %u / %u bytes\n",
              (int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0)
                  .count(),
              (unsigned)demo->poolUsed(), (unsigned)grassland3d::Demo::POOL_BYTES);
  ready = true;
  hooks.command = command;
  // With two scenes update() builds the next frame while the previous one
  // is drawn, and the platform says when to change over
  if (TWO_SCENES) hooks.present = [] { demo->present(); };
}

void update(const Frame &frame) {
  if (!ready) return;
  const Pointer &p = frame.pointer;
  switch (pointerEvents.next(p)) {
    case PointerEvents::DOWN: demo->pointerDown(p.x, p.y); break;
    case PointerEvents::MOVE: demo->pointerMove(p.x, p.y); break;
    case PointerEvents::UP: demo->pointerUp(); break;
    default: break;
  }
  if (LOG_SECONDS > 0 && frame.time - logSince >= LOG_SECONDS) {
    // Before update(): the renderer's statistics are those of the frame drawn
    logSince = frame.time;
    printStats();
  }
  demo->update(frame.time);
  for (int i = 0; i < grassland3d::Demo::STAGE_COUNT; i++) stageUs[i] += demo->stageUs()[i];
  logFrames++;
  if (!TWO_SCENES) demo->present();
}

void draw(g2::Graphics2D &g, int y, int rows, int core) {
  (void)rows;
  g.resetTransform();  // the demo places itself by the first row of the strip
  if (!ready) {
    // From setup(): the gauge on black
    g.clear(g2::Colors::BLACK);
    grassland3d::Demo::drawGauge(g, screenW, screenH, y, progress);
    return;
  }
  demo->drawBand(core, g, y);
}

}  // namespace app
