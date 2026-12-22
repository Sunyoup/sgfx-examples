// The frame loop on the Waveshare ESP32-P4 boards with the 8-DSI-TOUCH-A
// panel (see board.hpp). Board glue: an application does not need to change
// this file.

#include "board.hpp"

#include <driver/uart.h>
#include <driver/uart_vfs.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <atomic>
#include <cstdio>

#include "panel_init.h"
#include "panel_out.hpp"

namespace board {

namespace g2 = shapoco::gfx2d;

namespace {

// Of each core's 2D context: the state stack and the scratch memory of
// polygons, rounded rectangles and antialiased shapes
constexpr size_t ARENA2D_SCRATCH_BYTES = 16384;
constexpr uint32_t WORKER_STACK_BYTES = 16 * 1024;
constexpr int64_t LOG_INTERVAL_US = 5000000;
// The landscape frame turned a quarter counter-clockwise onto the portrait
// panel: its top along the panel's left edge, so the board is held turned a
// quarter clockwise from portrait. false turns it the other way.
constexpr bool TURN_CCW = true;
// Of the backlight, 0..255
constexpr uint8_t BRIGHTNESS = 200;
// The console's UART
constexpr uart_port_t CONSOLE_UART = (uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM;
// The panel's size, filled in by run()
int g_panelW = 0, g_panelH = 0;

App g_app = {};
Hooks g_hooks = {};
int g_stripRows = 0;
// The rows of the frame being drawn and the number of strips they make: the
// whole screen unless hooks.frameRect says fewer
int g_top = 0, g_bottom = SCREEN_H, g_strips = 0;
g2::Graphics2D g_gfx[2];  // one 2D context per drawing core

// The strips of a frame are drawn by whichever core takes them first, each
// core into the buffers of its own panel queue
std::atomic<int> g_nextStrip{0};
int g_cur[2] = {0, 0};  // the buffer each queue draws into next
uint32_t g_drawUs[2] = {0, 0};
TaskHandle_t g_mainTask = nullptr;
TaskHandle_t g_workerTask = nullptr;
// The second drawing core's stack: static, so always in the internal SRAM.
// From the heap it could land in the LP SRAM (0x5010xxxx) when setup() has
// taken nearly all the rest, and ShapoGFX's SIMD kernels fault there.
alignas(16) StackType_t g_workerStack[WORKER_STACK_BYTES / sizeof(StackType_t)];
StaticTask_t g_workerTcb;

void drawStrips(int core) {
  PanelOut &out = panelOut();
  g2::Graphics2D &g = g_gfx[core];
  for (;;) {
    const int s = g_nextStrip.fetch_add(1, std::memory_order_relaxed);
    if (s >= g_strips) break;
    const int y = g_top + s * g_stripRows;
    const int rows = std::min(g_stripRows, g_bottom - y);
    const int idx = g_cur[core];
    g_cur[core] ^= 1;
    // This buffer was pushed two strips ago, and the drain before the
    // previous strip's submit waited for that
    const int64_t t0 = esp_timer_get_time();
    g.setTarget({g2::PixelFormat::RGB565_SWAPPED, (int16_t)SCREEN_W, (int16_t)rows,
                 (uint32_t)(SCREEN_W * 2), out.buffer(core, idx)});
    g.resetTransform();
    g.translate(0.0f, (float)-y);
    g_app.draw(g, y, rows, core);
    g_drawUs[core] += (uint32_t)(esp_timer_get_time() - t0);
    // Only now wait for the previous strip: it went out while this one was
    // drawn
    out.drain(core);
    out.submit(core, idx, y, rows);
  }
}

// The rows of the next frame; every strip is up for taking again
void beginFrame(bool whole) {
  int top = 0, bottom = SCREEN_H;
  if (!whole && g_hooks.frameRect) {
    // (the rows only: the strips stay as wide as the screen)
    int left = 0, right = SCREEN_W;
    g_hooks.frameRect(left, top, right, bottom);
    top = std::clamp(top, 0, SCREEN_H);
    bottom = std::clamp(bottom, top, SCREEN_H);
  }
  g_top = top;
  g_bottom = bottom;
  g_strips = (bottom - top + g_stripRows - 1) / g_stripRows;
  g_nextStrip.store(0, std::memory_order_relaxed);
}

// hooks.command: the characters that have arrived on the console, complete
// lines to the application. Read from the UART driver of the console without
// waiting (installed in run()).
void pollConsole() {
  static char line[256];
  static int len = 0;
  uint8_t buf[64];
  for (;;) {
    const int n = uart_read_bytes(CONSOLE_UART, buf, sizeof(buf), 0);
    if (n <= 0) break;
    for (int i = 0; i < n; i++) {
      const char c = (char)buf[i];
      if (c == '\n' || c == '\r') {
        if (len > 0) {
          line[len] = 0;
          len = 0;
          g_hooks.command(line);
        }
      } else if (len < (int)sizeof(line) - 1) {
        line[len++] = c;
      }
    }
  }
}

void workerTask(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    drawStrips(1);
    xTaskNotifyGive(g_mainTask);
  }
}

Pointer pollTouch() {
  Pointer p = {};
  int x, y;
  if (board_touch_read(&x, &y)) {
    // Panel pixels (portrait) to the landscape frame, the way panel_ppa.cpp
    // turns the picture
    const int u = TURN_CCW ? g_panelH - 1 - y : y;
    const int v = TURN_CCW ? x : g_panelW - 1 - x;
    p.down = true;
    p.x = (int16_t)std::clamp(u / PANEL_SCALE, 0, SCREEN_W - 1);
    p.y = (int16_t)std::clamp(v / PANEL_SCALE, 0, SCREEN_H - 1);
  }
  return p;
}

[[noreturn]] void halt(const char *msg) {
  for (;;) {
    std::printf("board: %s\n", msg);
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

}  // namespace

void *alloc(size_t bytes, bool internal) {
  void *p = nullptr;
  for (int i = 0; i < 2 && !p; i++, internal = !internal) {
    p = heap_caps_aligned_alloc(
        16, bytes, (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM) | MALLOC_CAP_8BIT);
    if (p) {
      std::printf("board: %u bytes in %s\n", (unsigned)bytes, internal ? "internal RAM" : "PSRAM");
    }
  }
  if (!p) std::printf("board: %u bytes did not fit\n", (unsigned)bytes);
  return p;
}

void drawFrame() {
  beginFrame(true);
  drawStrips(0);
  panelOut().drain(0);
}

void run(const App &app) {
  g_app = app;
  const int cores = std::clamp(app.drawCores, 1, 2);

  board_panel_t panel = {};
  if (board_panel_init(&panel) != ESP_OK) halt("the panel did not come up");
  g_panelW = panel.width;
  g_panelH = panel.height;

  g_stripRows = std::clamp(app.stripRows, 1, SCREEN_H);
  // The strip buffers first, before anything breaks the internal RAM up
  if (!panelOut().init(panel.fb, panel.width, panel.height, TURN_CCW, SCREEN_W, SCREEN_H,
                       PANEL_SCALE, g_stripRows, cores)) {
    halt("panel output failed");
  }
  // The framebuffer is black now
  board_backlight_set(BRIGHTNESS);
  // Without it the screen still shows; the pointer is never down
  board_touch_init();
  for (int i = 0; i < cores; i++) {
    const size_t bytes = g2::Graphics2D::arenaBytes(ARENA2D_SCRATCH_BYTES);
    void *arena = alloc(bytes, !app.contextArenasInPsram);
    if (!arena || !g_gfx[i].init(arena, bytes)) halt("no memory for the 2D context");
  }

  // The panel and the contexts are ready: setup() may call drawFrame()
  app.setup(SCREEN_W, SCREEN_H);
  if (app.hooks) g_hooks = *app.hooks;
  // The console's input goes through the UART driver, and so does the output
  // once it is installed. A read takes what has arrived without waiting; a
  // print waits only while the transmit buffer is full.
  if (g_hooks.command) {
    if (uart_driver_install(CONSOLE_UART, 512, 1024, 0, nullptr, 0) == ESP_OK) {
      uart_vfs_dev_use_driver(CONSOLE_UART);
    }
  }
  // update() of the next frame overlaps the drawing of the current one
  const bool pipelined = g_hooks.present && cores == 2;

  g_mainTask = xTaskGetCurrentTaskHandle();
  // Pinned to the core app_main does not run on (it runs on core 0), on the
  // static stack
  if (cores == 2) {
    g_workerTask = xTaskCreateStaticPinnedToCore(workerTask, "draw1",
                                                 WORKER_STACK_BYTES / sizeof(StackType_t), nullptr,
                                                 5, g_workerStack, &g_workerTcb, 1);
    if (!g_workerTask) halt("worker task not created");
  }
  std::printf("board: %dx%d (x%d on the panel), %d strips of %d rows, %d core(s); internal RAM free %u, PSRAM free %u\n",
              SCREEN_W, SCREEN_H, PANEL_SCALE, (SCREEN_H + g_stripRows - 1) / g_stripRows, g_stripRows,
              cores,
              (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
              (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

  const int64_t start = esp_timer_get_time();
  int64_t prev = start, logSince = start, updateUs = 0;
  int frames = 0;
  bool first = true;
  g_drawUs[0] = g_drawUs[1] = 0;
  // The input, the console and update() of the application
  const auto update = [&] {
    const int64_t t0 = esp_timer_get_time();
    if (g_hooks.command) pollConsole();
    app.update((float)(t0 - start) * 1e-6f, first ? 0.0f : (float)(t0 - prev) * 1e-6f, Input{pollTouch(), 0});
    first = false;
    prev = t0;
    updateUs += esp_timer_get_time() - t0;
  };
  // Pipelined, every turn of the loop draws the frame presented; the first
  // one is made here
  if (pipelined) {
    update();
    g_hooks.present();
  }
  for (;;) {
    // The last strip of each queue is still going out when the next frame
    // starts; its first strip takes the other buffer
    if (pipelined) {
      // Core 1 draws the frame presented while core 0 builds the next one
      // and then takes what strips are left
      beginFrame(false);
      xTaskNotifyGive(g_workerTask);
      update();
      drawStrips(0);
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      // No draw() is running now
      g_hooks.present();
    } else {
      update();
      if (g_hooks.present) g_hooks.present();
      beginFrame(false);
      if (cores == 2) xTaskNotifyGive(g_workerTask);
      drawStrips(0);
      if (cores == 2) ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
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
    if (!app.noFrameYield) vTaskDelay(1);
  }
}

}  // namespace board
