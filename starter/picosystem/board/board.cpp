// The panel, the buttons and the frame loop on the Pimoroni PicoSystem (see
// board.hpp), after example/picosystem/demo3d/main.cpp of ShapoGFX 1.26.0. Board
// glue: an application does not need to change this file.
//
// The log (frame rate, time per frame, what the application prints) goes to
// SEGGER RTT through the debug probe (../monitor.sh), and the lines of
// Hooks::command come in the same way; there is no stdio over USB (its
// interrupts and RAM).

#include "board.hpp"

#include <malloc.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"
#include "hardware/sync.h"
#include "hardware/vreg.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "shapoco/gfx2d/strip_queue.hpp"

// The backlight, 0..100 as the PicoSystem SDK's backlight() takes it (75 is
// what the SDK sets: 45% of the time on). Fully on, the panel's black is
// visibly grey in a dark picture.
#ifndef BOARD_BACKLIGHT
#define BOARD_BACKLIGHT 75
#endif
// 250 MHz at 1.20 V, as the PicoSystem SDK runs it
#ifndef BOARD_SYS_KHZ
#define BOARD_SYS_KHZ 250000
#endif

extern "C" char __HeapLimit;  // (the linker script's)

namespace board {

namespace g2 = shapoco::gfx2d;

namespace {

// The ring: 6 strips of App::stripRows rows (23 KB with 8 rows). A 3D frame
// takes longer to draw than to send on this board, so more strips did not
// help the library's demo3d.
constexpr int STRIPS = 6;
// The panel's pixels at clk_peri (= clk_sys) / 4, 62.5 MHz; its commands at
// the PicoSystem SDK's 8 MHz
// Of each core's 2D context by default: the state stack and this much
// scratch memory for polygons, rounded rectangles and antialiased shapes.
// The same as the preview's (host/main.cpp).
constexpr size_t ARENA2D_SCRATCH_BYTES = 16384;
constexpr uint32_t PIXEL_HZ = 62500000, COMMAND_HZ = 8000000;
constexpr uint64_t LOG_INTERVAL_US = 5000000;
constexpr int LINE_MAX = 255;  // of a command line

spi_inst_t *const SPI = spi0;

App g_app = {};
Hooks g_hooks = {};  // the application's, from the end of setup() on
g2::Graphics2D g_gfx[2];  // one 2D context per drawing core

// ---------------------------------------------------------------------------
// The panel: an ST7789 on SPI0, brought up as the PicoSystem SDK does
// (hardware.cpp) but in 16-bit color. The pixels go out as 16-bit SPI frames,
// read by the DMA as 16-bit words and byte-swapped on the way (the strips are
// RGB565_SWAPPED, the panel's byte order in memory).

class Panel {
 public:
  // `pixels`: StripQueue::pixelBytes(RGB565_SWAPPED, SCREEN_W, stripRows,
  // STRIPS) bytes
  bool init(void *pixels, int stripRows);
  g2::StripQueue &queue() { return queue_; }

 private:
  static void lockPort(void *);
  static void unlockPort(void *);
  static void sendStrip(void *user, const g2::Strip &strip);
  static void waitPort(void *) { __wfe(); }
  static void dmaIrq();

  void command(uint8_t c, const uint8_t *data = nullptr, size_t n = 0);
  void window(int x, int y, int w, int h);
  void toCommands();
  void toPixels();
  void clear();

  int dma_ = -1;
  g2::StripQueue queue_;
};

Panel g_panel;
spin_lock_t *g_lock = nullptr;
uint32_t g_saved[2];  // the interrupt state of each core inside the lock

void __not_in_flash_func(Panel::lockPort)(void *) { g_saved[get_core_num()] = spin_lock_blocking(g_lock); }

void __not_in_flash_func(Panel::unlockPort)(void *) { spin_unlock(g_lock, g_saved[get_core_num()]); }

void __not_in_flash_func(Panel::dmaIrq)() {
  Panel &p = g_panel;
  if (!(dma_hw->ints0 & (1u << p.dma_))) return;
  dma_hw->ints0 = 1u << p.dma_;
  p.queue_.sent();  // (and sends the next strip, if it is drawn)
  __sev();
}

// In the order of the rows, one strip in flight at most: from a core's
// commit() or from the interrupt
void __not_in_flash_func(Panel::sendStrip)(void *user, const g2::Strip &strip) {
  Panel &p = *(Panel *)user;
  if (strip.first) {
    // The frame before has left: a window down to the bottom of the screen,
    // which the strips of this frame fill as one write
    p.toCommands();
    p.window(strip.x, strip.y, strip.target.width, SCREEN_H - strip.y);
    p.toPixels();
  }
  __dmb();  // the pixels in memory before the DMA reads them
  dma_channel_config c = dma_channel_get_default_config((uint)p.dma_);
  channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
  channel_config_set_read_increment(&c, true);
  channel_config_set_write_increment(&c, false);
  channel_config_set_dreq(&c, spi_get_dreq(SPI, true));
  channel_config_set_bswap(&c, true);
  dma_channel_configure((uint)p.dma_, &c, &spi_get_hw(SPI)->dr, strip.target.pixels, (uint32_t)(strip.bytes() / 2),
                        true);
}

// One command, chip select low for it alone (as the PicoSystem SDK sends them)
void Panel::command(uint8_t c, const uint8_t *data, size_t n) {
  gpio_put(PICOSYSTEM_LCD_CSN_PIN, 0);
  gpio_put(PICOSYSTEM_LCD_DC_PIN, 0);
  spi_write_blocking(SPI, &c, 1);
  if (n > 0) {
    gpio_put(PICOSYSTEM_LCD_DC_PIN, 1);
    spi_write_blocking(SPI, data, n);
  }
  gpio_put(PICOSYSTEM_LCD_CSN_PIN, 1);
}

void Panel::window(int x, int y, int w, int h) {
  const int x1 = x + w - 1, y1 = y + h - 1;
  const uint8_t cols[4] = {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x1 >> 8), (uint8_t)x1};
  const uint8_t rows[4] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y1 >> 8), (uint8_t)y1};
  command(0x2A, cols, 4);  // CASET
  command(0x2B, rows, 4);  // RASET
  command(0x2C);           // RAMWR
}

// The last pixels out, chip select up, 8-bit frames at the command clock
void Panel::toCommands() {
  while (spi_is_busy(SPI)) tight_loop_contents();
  gpio_put(PICOSYSTEM_LCD_CSN_PIN, 1);
  spi_set_baudrate(SPI, COMMAND_HZ);
  spi_set_format(SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
  // (the RX side, which nothing reads, emptied and its overrun cleared)
  while (spi_is_readable(SPI)) (void)spi_get_hw(SPI)->dr;
  spi_get_hw(SPI)->icr = SPI_SSPICR_RORIC_BITS;
}

// 16-bit frames at the pixel clock, chip select down for the data of RAMWR
void Panel::toPixels() {
  spi_set_baudrate(SPI, PIXEL_HZ);
  spi_set_format(SPI, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
  gpio_put(PICOSYSTEM_LCD_DC_PIN, 1);
  gpio_put(PICOSYSTEM_LCD_CSN_PIN, 0);
}

void Panel::clear() {
  toCommands();
  window(0, 0, SCREEN_W, SCREEN_H);
  toPixels();
  for (int n = SCREEN_W * SCREEN_H; n > 0; n--) {
    while (!spi_is_writable(SPI)) tight_loop_contents();
    spi_get_hw(SPI)->dr = 0;
  }
  toCommands();
}

bool Panel::init(void *pixels, int stripRows) {
  // Backlight off until the panel shows something
  const uint slice = pwm_gpio_to_slice_num(PICOSYSTEM_BACKLIGHT_PIN);
  pwm_config pwm = pwm_get_default_config();
  pwm_config_set_wrap(&pwm, 65535);
  pwm_init(slice, &pwm, true);
  pwm_set_gpio_level(PICOSYSTEM_BACKLIGHT_PIN, 0);
  gpio_set_function(PICOSYSTEM_BACKLIGHT_PIN, GPIO_FUNC_PWM);

  // From here to DISPON the PicoSystem SDK's _init_hardware() step for step
  // (panels were found that stay black when brought up otherwise), with
  // COLMOD 0x55 (16 bits) for the SDK's 0x03 (12 bits)
  spi_init(SPI, COMMAND_HZ);
  gpio_set_function(PICOSYSTEM_LCD_RESET_PIN, GPIO_FUNC_SIO);
  gpio_set_dir(PICOSYSTEM_LCD_RESET_PIN, GPIO_OUT);
  gpio_put(PICOSYSTEM_LCD_RESET_PIN, 0);
  sleep_ms(100);
  gpio_put(PICOSYSTEM_LCD_RESET_PIN, 1);
  gpio_set_function(PICOSYSTEM_LCD_DC_PIN, GPIO_FUNC_SIO);
  gpio_set_dir(PICOSYSTEM_LCD_DC_PIN, GPIO_OUT);
  gpio_set_function(PICOSYSTEM_LCD_CSN_PIN, GPIO_FUNC_SIO);
  gpio_set_dir(PICOSYSTEM_LCD_CSN_PIN, GPIO_OUT);
  gpio_set_function(PICOSYSTEM_LCD_SCLK_PIN, GPIO_FUNC_SPI);
  gpio_set_function(PICOSYSTEM_LCD_MOSI_PIN, GPIO_FUNC_SPI);
  gpio_put(PICOSYSTEM_LCD_CSN_PIN, 1);

  // Entries: command, data length, data; 0xFF ends the list
  static const uint8_t INIT[] = {
      0x36, 1, 0x04,                          // MADCTL
      0x35, 1, 0x00,                          // TEON
      0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33,  // FRMCTR2
      0x3A, 1, 0x55,                          // COLMOD: 16 bits per pixel
      0x26, 1, 0x01,                          // GAMSET
      0xB7, 1, 0x14,                          // GCTRL
      0xBB, 1, 0x25,                          // VCOMS
      0xC0, 1, 0x2C,                          // LCMCTRL
      0xC2, 1, 0x01,                          // VDVVRHEN
      0xC3, 1, 0x12,                          // VRHS
      0xC4, 1, 0x20,                          // VDVS
      0xD0, 2, 0xA4, 0xA1,                    // PWRCTRL1
      0xC6, 1, 0x1E,                          // FRCTRL2
      0xE0, 14, 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23,
      0xE1, 14, 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23,
      0xFF,
  };
  command(0x01);  // SWRESET
  sleep_ms(5);
  for (const uint8_t *p = INIT; *p != 0xFF; p += 2 + p[1]) command(p[0], p + 2, p[1]);
  command(0x21);  // INVON
  sleep_ms(115);
  command(0x11);  // SLPOUT
  command(0x29);  // DISPON

  dma_ = dma_claim_unused_channel(true);
  clear();
  // (the eye's response, as the SDK corrects for it: gamma 2.8)
  const float lit = std::pow((float)BOARD_BACKLIGHT * (1.0f / 100.0f), 2.8f);
  pwm_set_gpio_level(PICOSYSTEM_BACKLIGHT_PIN, (uint16_t)(lit * 65535.0f + 0.5f));

  g_lock = spin_lock_init((uint)spin_lock_claim_unused(true));
  g2::StripPort port;
  port.lock = lockPort, port.unlock = unlockPort;
  port.send = sendStrip, port.wait = waitPort;
  port.user = this;
  port.maxInFlight = 1;  // a DMA channel takes one buffer at a time
  if (!queue_.init({g2::PixelFormat::RGB565_SWAPPED, (int16_t)SCREEN_W, (int16_t)stripRows, (int16_t)STRIPS, pixels,
                    port})) {
    return false;
  }
  dma_channel_set_irq0_enabled((uint)dma_, true);
  irq_set_exclusive_handler(DMA_IRQ_0, dmaIrq);
  irq_set_enabled(DMA_IRQ_0, true);
  return true;
}

// ---------------------------------------------------------------------------
// Buttons: low when pressed (pulled up). In the order of the bits of
// app::Button.

constexpr uint BUTTON_PINS[] = {
    PICOSYSTEM_SW_UP_PIN, PICOSYSTEM_SW_DOWN_PIN, PICOSYSTEM_SW_LEFT_PIN, PICOSYSTEM_SW_RIGHT_PIN,
    PICOSYSTEM_SW_A_PIN,  PICOSYSTEM_SW_B_PIN,    PICOSYSTEM_SW_X_PIN,    PICOSYSTEM_SW_Y_PIN,
};

uint16_t pollButtons() {
  const uint32_t pins = ~gpio_get_all();
  uint16_t buttons = 0;
  for (size_t i = 0; i < sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]); i++) {
    if (pins & (1u << BUTTON_PINS[i])) buttons |= (uint16_t)(1u << i);
  }
  return buttons;
}

void initPins() {
  for (uint pin : BUTTON_PINS) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
  }
  // The RGB LED and the piezo, which come up undefined: off
  const uint outs[] = {PICOSYSTEM_LED_R_PIN, PICOSYSTEM_LED_G_PIN, PICOSYSTEM_LED_B_PIN, PICOSYSTEM_AUDIO_PIN};
  for (uint pin : outs) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, 0);
  }
}

// ---------------------------------------------------------------------------
// The frame loop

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
    g.setTarget(s.target);
    g.resetTransform();
    g.translate((float)-s.x, (float)-s.y);
    g_app.draw(g, s.y, s.target.height, core);
    q.commit(s);
  }
}

// Hooks::drawStream() draws the frame (set by core0 before core1 is woken)
bool g_streaming = false;

// Microseconds core1 drew in the frame, handed back through the FIFO
void core1Main() {
  for (;;) {
    (void)multicore_fifo_pop_blocking();
    __dmb();  // see the frame as core0 set it up
    const uint64_t t0 = time_us_64();
    if (g_streaming) {
      g_hooks.drawStream(g_gfx[1], 1);
    } else {
      drawStrips(1);
    }
    __dmb();
    multicore_fifo_push_blocking((uint32_t)(time_us_64() - t0));
  }
}

// Microseconds each core drew, summed over the log interval
uint64_t g_drawUs[2] = {0, 0};

// One frame, drawn by `cores` cores (core1 must be running for 2); its last
// strips are left on their way
void drawOneFrame(int cores) {
  const uint64_t t0 = time_us_64();
  // Both cores take strips until the frame has none left; the renderer takes
  // them itself when the application streams (it begins the frame)
  g2::StripQueue &q = g_panel.queue();
  g_streaming = g_hooks.beginStream && g_hooks.drawStream && g_hooks.beginStream(q);
  if (!g_streaming) {
    int left = 0, top = 0, right = SCREEN_W, bottom = SCREEN_H;
    if (g_hooks.frameRect) {
      g_hooks.frameRect(left, top, right, bottom);
      left = std::max(left, 0);
      top = std::max(top, 0);
      right = std::min(right, SCREEN_W);
      bottom = std::min(bottom, SCREEN_H);
      if (left >= right || top >= bottom) return;
    }
    q.beginFrame((int16_t)left, (int16_t)top, (int16_t)(right - left), (int16_t)(bottom - top));
  }
  if (cores == 2) {
    __dmb();
    multicore_fifo_push_blocking(0);
  }
  if (g_streaming) {
    g_hooks.drawStream(g_gfx[0], 0);
  } else {
    drawStrips(0);
  }
  g_drawUs[0] += time_us_64() - t0;
  if (cores == 2) {
    g_drawUs[1] += multicore_fifo_pop_blocking();
    __dmb();
  }
}

// The characters typed on the console since the last frame; a complete line
// goes to the application. Returns at once when there are none.
void pollConsole() {
  static char line[LINE_MAX + 1];
  static int len = 0;
  // (at most a line per frame, so that pasted text cannot hold a frame up)
  for (int n = 0; n <= LINE_MAX; n++) {
    const int c = getchar_timeout_us(0);
    if (c < 0) return;  // PICO_ERROR_TIMEOUT: nothing more
    if (c == '\r' || c == '\n') {
      if (len == 0) continue;  // (the second half of CR LF, an empty line)
      line[len] = 0;
      len = 0;
      g_hooks.command(line);
      return;
    }
    if (len < LINE_MAX) line[len++] = (char)c;
  }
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

void drawFrame() {
  drawOneFrame(1);
  g_panel.queue().flush();
  g_drawUs[0] = 0;
}

void run(const App &app) {
  // 250 MHz needs 1.20 V; clk_peri from clk_sys again (the SDK moves it to
  // the 48 MHz USB PLL when the system clock changes)
  vreg_set_voltage(VREG_VOLTAGE_1_20);
  sleep_ms(10);
  const bool clockOk = set_sys_clock_khz(BOARD_SYS_KHZ, false);
  const uint32_t sysHz = clock_get_hz(clk_sys);
  clock_configure(clk_peri, 0, CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS, sysHz, sysHz);
  stdio_init_all();
  initPins();
  g_app = app;
  const int cores = std::clamp(app.drawCores, 1, 2);
  // (a strip of the queue has 255 rows at most)
  const int stripRows = std::clamp(app.stripRows, 1, std::min(SCREEN_H, 255));

  // The strip buffers first, before anything breaks the heap up
  void *strips =
      alloc(g2::StripQueue::pixelBytes(g2::PixelFormat::RGB565_SWAPPED, SCREEN_W, stripRows, STRIPS), true);
  const bool panelOk = strips && g_panel.init(strips, stripRows);

  std::printf("board: %dx%d, %d strips of %d rows, %d core(s), clk_sys %lu Hz%s\n", SCREEN_W, SCREEN_H, STRIPS,
              stripRows, cores, (unsigned long)sysHz, clockOk ? "" : " (not as asked)");
  if (!panelOk) halt("the strip buffers did not fit");
  for (int i = 0; i < cores && app.arena2dBytes >= 0; i++) {
    const size_t bytes =
        app.arena2dBytes > 0 ? (size_t)app.arena2dBytes : g2::Graphics2D::arenaBytes(ARENA2D_SCRATCH_BYTES);
    void *arena = alloc(bytes, true);
    if (!arena || !g_gfx[i].init(arena, bytes)) halt("no memory for the 2D context");
  }

  app.setup(SCREEN_W, SCREEN_H);
  // (only now: the application fills its hooks in during setup(), and
  // drawFrame() from inside setup() uses none)
  if (app.hooks) g_hooks = *app.hooks;
  std::printf("board: heap left %u\n", (unsigned)heapLeft());
  // (core1's stack is the SDK's, in SCRATCH_X: PICO_CORE1_STACK_SIZE)
  if (cores == 2) multicore_launch_core1(core1Main);

  const uint64_t start = time_us_64();
  uint64_t prev = start, logSince = start, updateUs = 0;
  int frames = 0;
  bool first = true;
  for (;;) {
    // (the last strips of the frame before are still going out)
    const uint64_t t0 = time_us_64();
    if (g_hooks.command) pollConsole();
    const Input input = {Pointer{false, 0, 0}, pollButtons()};
    app.update((float)(t0 - start) * 1e-6f, first ? 0.0f : (float)(t0 - prev) * 1e-6f, input);
    // Nothing is being drawn now, so what update() built can be shown at
    // once
    if (g_hooks.present) g_hooks.present();
    first = false;
    prev = t0;
    updateUs += time_us_64() - t0;

    drawOneFrame(cores);
    frames++;

    const uint64_t now = time_us_64();
    if (now - logSince >= LOG_INTERVAL_US) {
      const int fps10 = (int)((uint64_t)frames * 10000000 / (now - logSince));
      std::printf("board: %d.%d fps, us/frame: update %llu, draw core0 %llu core1 %llu, of which waiting for a "
                  "strip %llu / %llu\n",
                  fps10 / 10, fps10 % 10, updateUs / frames, g_drawUs[0] / frames, g_drawUs[1] / frames,
                  g_waitUs[0] / frames, g_waitUs[1] / frames);
      frames = 0;
      updateUs = g_drawUs[0] = g_drawUs[1] = 0;
      g_waitUs[0] = g_waitUs[1] = 0;
      logSince = now;
    }
  }
}

}  // namespace board
