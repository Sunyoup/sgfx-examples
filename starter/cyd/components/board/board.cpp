// The frame loop on the Cheap Yellow Display (see board.hpp). Board glue: an
// application does not need to change this file. After the loop of
// ShapoGFX's example/cyd/demo3d/main/app_main.cpp.

#include "board.hpp"

#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <cstdio>

#include "device.hpp"

namespace board {

namespace g2 = shapoco::gfx2d;

namespace {

// Of each core's 2D context: the state stack and the scratch memory of
// polygons, rounded rectangles and antialiased shapes (as in the preview)
constexpr size_t ARENA2D_SCRATCH_BYTES = 16384;
constexpr uint32_t WORKER_STACK_BYTES = 8 * 1024;
constexpr int64_t LOG_INTERVAL_US = 5000000;
// The ring holds this many rows of the picture (8 strips of 8 rows): how far
// the cores may draw ahead of the transfer, and how much of a frame goes out
// while the next is built. Taller strips make it a ring of fewer, but of
// one more than the cores that draw at least.
constexpr int RING_ROWS = 64;
// A resistive panel loses a finger for moments: off the screen for this long
// is a release
constexpr int64_t RELEASE_US = 80000;
// Byte-addressable data RAM. MALLOC_CAP_INTERNAL alone may give memory of
// the ESP32's IRAM, where a write of a byte panics.
constexpr uint32_t RAM_CAPS = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;

App g_app = {};
Device g_device;
g2::Graphics2D g_gfx[2];  // one 2D context per drawing core

uint32_t g_drawUs[2] = {0, 0};
TaskHandle_t g_mainTask = nullptr;
TaskHandle_t g_workerTask = nullptr;

// The strips of a frame are drawn by whichever core takes them first; the
// queue sends them in the order of their rows
void drawStrips(int core) {
  g2::StripQueue &queue = g_device.panel().queue();
  g2::Graphics2D &g = g_gfx[core];
  g2::Strip strip;
  for (;;) {
    const g2::StripStatus status = queue.acquire(strip);
    if (status == g2::StripStatus::DONE) break;
    if (status == g2::StripStatus::BUSY) {
      queue.waitFree();  // every strip of the ring is drawn or on its way
      continue;
    }
    const int64_t t0 = esp_timer_get_time();
    g.setTarget(strip.target);
    g.resetTransform();
    g.translate(0.0f, (float)-strip.y);
    g_app.draw(g, strip.y, strip.target.height, core);
    g_drawUs[core] += (uint32_t)(esp_timer_get_time() - t0);
    queue.commit(strip);
  }
}

void workerTask(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    drawStrips(1);
    xTaskNotifyGive(g_mainTask);
  }
}

Pointer pollTouch(int64_t now) {
  static Pointer last = {};
  static int64_t lastDown = 0;
  int x = 0, y = 0;
  if (g_device.readTouch(x, y)) {
    last = {true, (int16_t)x, (int16_t)y};
    lastDown = now;
  } else if (last.down && now - lastDown > RELEASE_US) {
    last.down = false;
  }
  return last;
}

[[noreturn]] void halt(const char *msg) {
  for (;;) {
    std::printf("board: %s\n", msg);
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

}  // namespace

void *alloc(size_t bytes, bool /*internal*/) {
  void *p = heap_caps_aligned_alloc(16, bytes, RAM_CAPS);
  if (p) {
    std::printf("board: %u bytes of RAM\n", (unsigned)bytes);
  } else {
    std::printf("board: %u bytes did not fit (free %u, largest block %u)\n", (unsigned)bytes,
                (unsigned)heap_caps_get_free_size(RAM_CAPS), (unsigned)heap_caps_get_largest_free_block(RAM_CAPS));
  }
  return p;
}

void run(const App &app) {
  g_app = app;
  const int cores = std::clamp(app.drawCores, 1, 2);
  // (a strip of the queue has 255 rows at most)
  const int stripRows = std::clamp(app.stripRows, 1, SCREEN_H);
  const int strips = std::clamp(std::max(RING_ROWS / stripRows, cores + 1), 2, (int)g2::StripQueue::STRIPS_MAX);

  // The strip ring first, before anything breaks the RAM up. This shows the
  // calibration screen too, when one is due, and returns after it.
  if (!g_device.init(stripRows, true, strips)) halt("panel output failed");
  if (g_device.panel().width() != SCREEN_W || g_device.panel().height() != SCREEN_H) {
    halt("the panel is not in landscape");
  }
  for (int i = 0; i < cores; i++) {
    const size_t bytes = g2::Graphics2D::arenaBytes(ARENA2D_SCRATCH_BYTES);
    void *arena = alloc(bytes, true);
    if (!arena || !g_gfx[i].init(arena, bytes)) halt("no memory for the 2D context");
  }

  app.setup(SCREEN_W, SCREEN_H);

  g_mainTask = xTaskGetCurrentTaskHandle();
  // Pinned to the core app_main does not run on (it runs on core 0)
  if (cores == 2 && xTaskCreatePinnedToCore(workerTask, "draw1", WORKER_STACK_BYTES, nullptr, 5,
                                            &g_workerTask, 1) != pdPASS) {
    halt("worker task not created");
  }
  std::printf("board: %dx%d, ring of %d strips of %d rows, %d core(s); RAM free %u, largest block %u\n",
              SCREEN_W, SCREEN_H, strips, stripRows, cores, (unsigned)heap_caps_get_free_size(RAM_CAPS),
              (unsigned)heap_caps_get_largest_free_block(RAM_CAPS));

  g2::StripQueue &queue = g_device.panel().queue();
  const int64_t start = esp_timer_get_time();
  int64_t prev = start, logSince = start, updateUs = 0;
  int frames = 0;
  bool first = true;
  for (;;) {
    const int64_t t0 = esp_timer_get_time();
    app.update((float)(t0 - start) * 1e-6f, first ? 0.0f : (float)(t0 - prev) * 1e-6f,
               Input{pollTouch(t0), 0});
    first = false;
    prev = t0;
    const int64_t t1 = esp_timer_get_time();
    updateUs += t1 - t0;

    // The cores draw strips until the frame has none left; its last ones go
    // out while the next frame is built
    queue.beginFrame(0, 0, SCREEN_W, SCREEN_H);
    if (cores == 2) xTaskNotifyGive(g_workerTask);
    drawStrips(0);
    if (cores == 2) ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    frames++;

    const int64_t t2 = esp_timer_get_time();
    if (t2 - logSince >= LOG_INTERVAL_US) {
      const int fps10 = (int)((int64_t)frames * 10000000 / (t2 - logSince));
      std::printf("board: %d.%d fps, us/frame: update %lld, draw core0 %u core1 %u\n", fps10 / 10,
                  fps10 % 10, updateUs / frames, (unsigned)(g_drawUs[0] / frames),
                  (unsigned)(g_drawUs[1] / frames));
      frames = 0;
      updateUs = 0;
      g_drawUs[0] = g_drawUs[1] = 0;
      logSince = t2;
    }
    // A frame that takes no time must not starve the other tasks (Wi-Fi,
    // the idle task) of core 0
    vTaskDelay(1);
  }
}

}  // namespace board
