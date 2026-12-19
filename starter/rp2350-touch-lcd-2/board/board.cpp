// The frame loop on the Waveshare RP2350-Touch-LCD-2 (see board.hpp), after
// example/rp2common/runner.cpp of ShapoGFX in its stream mode. Board glue: an
// application does not need to change this file.

#include "board.hpp"

#include <malloc.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "clocks.hpp"
#include "diag.hpp"
#include "hardware/i2c.h"
#include "hardware/spi.h"
#include "hardware/sync.h"
#include "panel_st7789.hpp"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "shapoco/gfx2d/strip_queue.hpp"
#include "touch_cst816.hpp"

// The pins come from the board header (boards/waveshare_rp2350_touch_lcd_2.h)
#ifndef BOARD_LCD_SPI
#error "the board header does not name the panel pins (BOARD_LCD_*)"
#endif

// SPI clock of the panel: clk_peri (clk_sys / 2, 125 MHz) / 2
#ifndef BOARD_LCD_BAUD
#define BOARD_LCD_BAUD 62500000
#endif
// 1 turns the screen by 180 degrees (the USB connector on the other side)
#ifndef BOARD_LCD_FLIP
#define BOARD_LCD_FLIP 0
#endif
#ifndef BOARD_BACKLIGHT
#define BOARD_BACKLIGHT 200
#endif

extern "C" char __HeapLimit;  // (the linker script's)

namespace board {

namespace g2 = shapoco::gfx2d;

namespace {

// The ring: 8 strips of App::stripRows rows. With 8 rows (40 KB) it was as
// fast as two strips of 80 rows (100 KB) in the library's demo3d on this
// board; with 4 strips of 8 rows the cores waited for the panel more often.
constexpr int STRIPS = 8;
// Of each core's 2D context: the state stack and the scratch memory of
// polygons, rounded rectangles and antialiased shapes
constexpr size_t ARENA2D_SCRATCH_BYTES = 16384;
constexpr uint64_t LOG_INTERVAL_US = 5000000;

App g_app = {};
St7789Panel g_panel;
Cst816Touch g_touch;
bool g_touchOk = false;
g2::Graphics2D g_gfx[2];  // one 2D context per drawing core

// Microseconds each core waited for a free strip in the frames of the log
// interval (part of its drawing time)
uint64_t g_waitUs[2] = {0, 0};

// Take strips of the frame until none are left
void drawStrips(int core) {
  g2::StripQueue &q = g_panel.queue();
  g2::Graphics2D &g = g_gfx[core];
  g2::Strip s;
  for (;;) {
    const g2::StripStatus st = q.acquire(s);
    if (st == g2::StripStatus::DONE) return;
    if (st == g2::StripStatus::BUSY) {
      const uint64_t t0 = time_us_64();
      q.waitFree();
      g_waitUs[core] += time_us_64() - t0;
      continue;
    }
    diagMark(core, Phase::DRAW, s.y);
    g.setTarget(s.target);
    g.resetTransform();
    g.translate(0.0f, (float)-s.y);
    g_app.draw(g, s.y, s.target.height, core);
    __dmb();  // the pixels written before the strip is handed to the DMA
    q.commit(s);
  }
}

// core1's stack, larger than the SDK's 2 KB (PICO_CORE1_STACK_SIZE is 0, so
// SCRATCH_X is left to core0's stack, which grows down into it from
// SCRATCH_Y: 8 KB)
constexpr size_t CORE1_STACK_BYTES = 8192;
uint32_t g_core1Stack[CORE1_STACK_BYTES / 4];

// Microseconds core1 drew in the frame, handed back through the FIFO
void core1Main() {
  for (;;) {
    diagMark(1, Phase::IDLE, 0);
    (void)multicore_fifo_pop_blocking();
    __dmb();  // see the frame as core0 set it up
    const uint64_t t0 = time_us_64();
    drawStrips(1);
    __dmb();
    multicore_fifo_push_blocking((uint32_t)(time_us_64() - t0));
  }
}

// One pointer, in screen pixels. The touch reports the panel's portrait
// coordinates; the landscape screen has x along the touch's y (Waveshare's
// demo maps them so too).
Pointer pollTouch() {
  Pointer p = {};
  int tx = 0, ty = 0;
  if (!g_touchOk || !g_touch.read(tx, ty)) return p;
  int x = std::clamp(ty, 0, SCREEN_W - 1);
  int y = std::clamp(SCREEN_H - 1 - tx, 0, SCREEN_H - 1);
  if (BOARD_LCD_FLIP) {
    x = SCREEN_W - 1 - x;
    y = SCREEN_H - 1 - y;
  }
  p.down = true;
  p.x = (int16_t)x;
  p.y = (int16_t)y;
  return p;
}

// What malloc() can still give: the free blocks of the heap and the part
// of it never taken
size_t heapLeft() { return (size_t)mallinfo().fordblks + (size_t)(&__HeapLimit - (char *)sbrk(0)); }

[[noreturn]] void halt(const char *msg) {
  for (;;) {
    std::printf("board: %s\n", msg);
    sleep_ms(2000);
  }
}

}  // namespace

void *alloc(size_t bytes, bool) {
  // malloc() aligns to 8 bytes; the block is never freed, so the pointer
  // may be moved up
  void *p = std::malloc(bytes + 8);
  if (!p) {
    std::printf("board: %u bytes did not fit (heap left %u)\n", (unsigned)bytes, (unsigned)heapLeft());
    return nullptr;
  }
  p = (void *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
  std::printf("board: %u bytes, heap left %u\n", (unsigned)bytes, (unsigned)heapLeft());
  return p;
}

void run(const App &app) {
  // 250 MHz at 1.20 V, clk_peri at 125 MHz (see clocks.hpp); before stdio
  const bool clockOk = initClocks(defaultClockConfig());
  stdio_init_all();
  g_app = app;
  const int cores = std::clamp(app.drawCores, 1, 2);
  // (a strip of the queue has 255 rows at most)
  const int stripRows = std::clamp(app.stripRows, 1, std::min(SCREEN_H, 255));

  // The panel first: its reset also resets the touch controller. The strip
  // buffers with it, before anything breaks the heap up
  PanelConfig pc = {};
  pc.spi = SPI_INSTANCE(BOARD_LCD_SPI);
  pc.sckPin = BOARD_LCD_SCK_PIN;
  pc.mosiPin = BOARD_LCD_MOSI_PIN;
  pc.csPin = BOARD_LCD_CS_PIN;
  pc.dcPin = BOARD_LCD_DC_PIN;
  pc.rstPin = BOARD_LCD_RST_PIN;
  pc.blPin = BOARD_LCD_BL_PIN;
  pc.nativeW = BOARD_LCD_WIDTH;
  pc.nativeH = BOARD_LCD_HEIGHT;
  pc.baud = BOARD_LCD_BAUD;
  pc.landscape = true;
  pc.flip = BOARD_LCD_FLIP != 0;
  pc.backlight = BOARD_BACKLIGHT;
  const bool panelOk = g_panel.init(pc, stripRows, STRIPS);
  if (panelOk) {
    g_panel.clear();
    g_panel.setBacklight(pc.backlight);
  }

  TouchConfig tc = {};
  tc.i2c = I2C_INSTANCE(BOARD_TOUCH_I2C);
  tc.sdaPin = BOARD_TOUCH_SDA_PIN;
  tc.sclPin = BOARD_TOUCH_SCL_PIN;
  tc.addr = BOARD_TOUCH_ADDR;
  tc.baud = 400000;
  g_touchOk = g_touch.init(tc);

  // Give a USB terminal a moment to attach, so that the header is seen
  sleep_ms(1500);
  const ClockReport &cr = clockReport();
  std::printf("board: %dx%d, %d strips of %d rows, %d core(s)\n", SCREEN_W, SCREEN_H, STRIPS, stripRows, cores);
  std::printf("board: clk_sys %lu Hz%s, clk_peri %lu Hz, SPI %lu Hz, QMI timing 0x%08lx -> 0x%08lx\n",
              (unsigned long)cr.sysHz, clockOk ? "" : " (not as asked)", (unsigned long)cr.periHz,
              (unsigned long)g_panel.baud(), (unsigned long)cr.qmiTimingBefore, (unsigned long)cr.qmiTimingAfter);
  std::printf("board: touch %s, chip id 0x%02x\n", g_touchOk ? "ok" : "does not answer", g_touch.chipId());
  diagReport();
  if (!panelOk) halt("the strip buffers did not fit");
  if (g_panel.width() != SCREEN_W || g_panel.height() != SCREEN_H) halt("the panel is not 320x240");

  for (int i = 0; i < cores; i++) {
    const size_t bytes = g2::Graphics2D::arenaBytes(ARENA2D_SCRATCH_BYTES);
    void *arena = alloc(bytes, true);
    if (!arena || !g_gfx[i].init(arena, bytes)) halt("no memory for the 2D context");
  }

  app.setup(SCREEN_W, SCREEN_H);
  std::printf("board: heap left %u\n", (unsigned)heapLeft());
  if (cores == 2) multicore_launch_core1_with_stack(core1Main, g_core1Stack, sizeof(g_core1Stack));

  const uint64_t start = time_us_64();
  uint64_t prev = start, logSince = start, updateUs = 0, draw0Us = 0, draw1Us = 0;
  int frames = 0;
  bool first = true;
  diagStartWatchdog();
  for (;;) {
    diagFeedWatchdog();
    diagMark(0, Phase::UPDATE, 0);
    // (the last strips of the frame before are still going out)
    const uint64_t t0 = time_us_64();
    const Input input = {pollTouch(), 0};
    app.update((float)(t0 - start) * 1e-6f, first ? 0.0f : (float)(t0 - prev) * 1e-6f, input);
    first = false;
    prev = t0;
    const uint64_t t1 = time_us_64();
    updateUs += t1 - t0;

    // Both cores take strips until the frame has none left
    g_panel.queue().beginFrame(0, 0, (int16_t)SCREEN_W, (int16_t)SCREEN_H);
    if (cores == 2) {
      __dmb();
      multicore_fifo_push_blocking(0);
    }
    drawStrips(0);
    const uint64_t t2 = time_us_64();
    draw0Us += t2 - t1;
    if (cores == 2) {
      diagMark(0, Phase::WAIT_CORE1, 0);
      draw1Us += multicore_fifo_pop_blocking();
      __dmb();
    }
    frames++;

    diagMark(0, Phase::END_FRAME, 0);
    const uint64_t now = time_us_64();
    if (now - logSince >= LOG_INTERVAL_US) {
      const int fps10 = (int)((uint64_t)frames * 10000000 / (now - logSince));
      std::printf("board: %d.%d fps, us/frame: update %llu, draw core0 %llu core1 %llu, of which waiting for a "
                  "strip %llu / %llu\n",
                  fps10 / 10, fps10 % 10, updateUs / frames, draw0Us / frames, draw1Us / frames,
                  g_waitUs[0] / frames, g_waitUs[1] / frames);
      frames = 0;
      updateUs = draw0Us = draw1Us = 0;
      g_waitUs[0] = g_waitUs[1] = 0;
      logSince = now;
    }
  }
}

}  // namespace board
