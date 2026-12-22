# Working in this project (for coding agents)

A ShapoGFX application for the **Waveshare ESP32-P4-NANO / ESP32-P4-WIFI6-DB** with
the **8-DSI-TOUCH-A** panel (ESP32-P4 v3.x, 800x1280 MIPI-DSI touch panel, 32 MB
PSRAM), ESP-IDF 6.1 (the chip revision v3 needs it; checked with v6.1 on a v3.2
chip). It started as a copy of `starter/waveshare_p4` of
[sgfx-examples](https://github.com/shapoco/sgfx-examples), whose sample application
(a turning cube under a clock) is to be replaced. Once the project is something else,
rewrite `README.md` and the first paragraph of this file to describe it.

**The application's screen is 640x400 in landscape,** not 800x1280: it draws a frame
of 640x400 pixels, and the board shows every pixel as 2x2 panel pixels, turned a
quarter onto the portrait panel (the PPA of the ESP32-P4 scales and turns each strip
on its way into the panel's framebuffer). `setup()` gets 640 and 400, all drawing
coordinates and the touch position (`Frame::pointer`) are in those frame pixels, and
so is the preview's PNG. Text and thin lines come out twice as large and as coarse as
the panel could show them.

Read `$SHAPOGFX_PATH/AGENTS.md` first: what the library can and cannot do, where its
documentation is, and recipes. `SHAPOGFX_PATH` must point at a clone of
https://github.com/shapoco/shapo-gfx.

## Layout

| Path | What | Edit? |
|---|---|---|
| `app/` | The application: everything that is drawn. ShapoGFX and standard C++ only. Every `.cpp` here is built for the board and for the preview. | **Yes, this is the work** |
| `app/app.hpp` | The three entry points (`setup`, `update`, `draw`) and what the app may ask of the platform | Extend as needed |
| `app/config.hpp` | `DRAW_CORES` and `STRIP_ROWS` | To tune |
| `main/main.cpp` | Entry point on the board. Board-only services (Wi-Fi, HTTP, time, sensors) start here. | When the app needs such services |
| `host/main.cpp` | Entry point of the preview on the PC | When `app.hpp` gains platform functions or inputs |
| `web/` | The same application for a browser (`make -C web`, needs Emscripten): `web/site/` is a page that runs it. `make -C web check` runs it in Node. | No (`web/Makefile` for ShapoGFX options) |
| `components/board/` | Panel output, touch, serial console, frame loop | No |
| `sdkconfig.defaults`, `host/CMakeLists.txt` | Build options, kept in step with each other | For ShapoGFX options |

## Loop

1. Write the application in `app/`.
2. `./preview.sh -t 5 out.png` builds it for the PC and writes the frame at 5 seconds.
   **Open the PNG and look at it.** `./preview.sh -n 4 -i 2 out.png` writes four frames
   2 seconds apart (`-g 2` puts them on one sheet, two per row; `-a` makes one animated PNG); `-p X,Y` holds a touch down, `-b LA` buttons; `-c 2026-12-19T21:00` sets the clock. `-z WxH` sets another screen size, `-x 'LINE'` sends a line to `app::hooks.command`, `-o X,Y` is a mouse hovering.
   Repeat until the picture is right. When the screen depends on data (weather, sensor
   values), add options to `host/main.cpp` that feed sample data, and look at each case.
3. `./build.sh` builds the firmware (ESP-IDF from `$IDF_PATH`, default `~/esp/esp-idf`).
   Use the script, not plain `idf.py build`: it reconfigures first, without which a
   newly added source file is silently left out.
4. `./run.sh [PORT]` flashes, `./monitor.sh [PORT]` shows the log: frames per second
   and the time per frame every 5 seconds, plus what the app prints.

If no board is attached, stop after step 3 and say that the firmware was built but
not run.

The preview does not show what fails on the board alone: memory that does not fit or
lands in the wrong place (see "Things that go wrong" below), the frame rate, stack
overflows. After the first run on the board read the log: the `board:` lines say
what was allocated where and how much internal RAM is left.

## Rules of the application code

- `app::update()` runs once per frame; `app::draw()` runs once per **strip** (20 times
  per frame with 20 rows), each time clipped to other rows. Compute in `update()`,
  only read in `draw()`. Drawing calls take screen coordinates.
  Whatever `draw()` does costs once per strip: skip groups of calls whose bounding
  box misses the rows `[y, y + rows)`, and draw a panel that rarely changes (text,
  icons, translucent boxes) into an off-screen `ARGB4444` surface when it changes,
  then `drawImage()` that in `draw()`. Clear such a surface to the panel's color with
  alpha 0, not to `TRANSPARENT`, or its translucent parts come out darkened
  (`$SHAPOGFX_PATH/docsrc/gfx2d/surface.rst`, "Caching a translucent overlay").
- No `malloc` / `new` per frame. Take memory once in `app::setup()` with
  `platform::alloc()`: `Memory::FAST` for renderer arenas, `Memory::LARGE` for big
  buffers (off-screen surfaces, decoded pictures).
  Internal RAM is the scarce one. With one drawing core and strips of 20 rows
  (25.6 KB each, two per drawing core) the sample left 282 KB of internal RAM free
  when the frame loop started (the log tells: `internal RAM free`). The PSRAM also
  holds the panel's framebuffer (2 MB); 31 MB of it was free.
- Keep `app/` free of ESP-IDF headers, or the preview stops building. What the
  app needs from the board (weather data, sensor values, settings) goes through
  functions declared in `app.hpp`: the app declares e.g.
  `void app::setWeather(const Weather &)`, `main/` calls it from a task when new data
  arrived, and `host/main.cpp` calls it with sample data so that the preview shows the
  same screens. Copy the data under a lock or swap a pointer; `draw()` may be running.
- Wall-clock time: `platform::localTime()`, not `std::time()`. It is false until the
  clock is set, so draw something sensible for that case. On the board, `main/` sets the
  clock (SNTP or the RTC) and the time zone (`setenv("TZ", "JST-9", 1); tzset();`); in
  the preview, `-c` chooses the moment.
- Board services start in `startServices()` of `main/main.cpp`, which runs after the
  board is up (`board::run()` never returns, so code after it never runs).
- Assets are converted at build time with the tools in `$SHAPOGFX_PATH/bin`
  (`img2cpp`, `gltf2cpp`, `svg2cpp`). Put sources and a script that regenerates the
  headers in `assets/`, and the generated files in `app/gen/`. A generated header
  defines its data (`static const`): include each from exactly one `.cpp`
  (an `assets.cpp` that exposes pointers), or the data is in flash once per includer.
- Both builds compile every `.cpp` directly in `app/` (not in subdirectories), so
  generated headers in `app/gen/` are only compiled where they are included.
- Fonts: `$SHAPOGFX_PATH/bin/font2cpp --size 18 --size 32 --name Jp --chars-from
  'app/*.cpp' Font.ttf app/gen/font_jp.hpp` converts a TTF for exactly the characters
  the sources contain (plus ASCII); include the header wherever text is drawn and
  `g.setFont(&fonts::Jp32)`. It needs Node.js (it runs `lv_font_conv` through `npx`).
  Run it again when the strings change; text that arrives at run time needs its
  characters named with `--chars` or `--range`, and a full CJK range is megabytes.
- Placing text: `g.setTextAlign(TextAlign::CENTER)` or `RIGHT` makes `drawString(x, y,
  ...)` center each line on `x` or end it there. The line box of a font is taller
  than its letters; to center vertically or to fit a box, use the ink box of
  `g.textMetrics(str)` (`inkX`, `inkY`, `inkWidth`, `inkHeight`).
- Flash budget: a full-screen 640x400 picture in a 16-bit format is 512 KB. The app
  partition of this configuration is 1.5 MB, of which the starter takes 0.46 MB; for
  more, add a `partitions.csv` with a larger factory partition (the flash is 16 MB on the NANO, 32 MB on the WIFI6-DB; `sdkconfig.defaults` says 16 MB)
  and select it in `sdkconfig.defaults`.
  Or keep pictures compressed: `img2cpp --compress` (typically a fifth to a half
  of the size) and `shapoco::gfx2d::decompress()` (`shapoco/gfx2d/compressed.hpp`)
  into memory from `platform::alloc(bytes, Memory::LARGE)` in `setup()`, or when the
  screen changes (a full-screen picture takes on the order of 0.1 s to expand).
- Input: this board has a touch panel (`Frame::pointer`, in pixels of the 640x400
  frame, the first touch point of the GT911) and no buttons the application sees: `Frame::buttons` is always 0.
- With `DRAW_CORES = 2` in `app/config.hpp`, `draw()` runs on both cores at once: per-core
  state must be indexed by `core`, and a `Graphics3D` needs
  `Config::renderContexts = 2`.

## Optional entry points (`app::hooks`) on this board

An application assigns them in `app::setup()`; `app.hpp` says what each is for.

- `command`: lines typed in `./monitor.sh` (the console on UART0, which the USB-C
  port reaches through a CH343) reach it, read without waiting once per frame before
  `update()`. When it is set the board installs the UART driver, and `printf` goes
  through the driver too: a print waits only while its 1 KB transmit buffer is full.
  Not yet tried on the board.
- `present`: with `DRAW_CORES = 2`, `update()` of the next frame runs on core 0 while
  core 1 already draws the current one; `present()` is called when no `draw()` runs.
- `frameRect`: only its rows are drawn and sent, at the full width (the columns are ignored on this board); the panel keeps the others.
- `beginStream` / `drawStream`: ignored (the panel output is not a `StripQueue`);
  `draw()` is always used.
- `platform::drawFrame()` works inside `setup()`: the panel is up by then.

`main/main.cpp` also passes two options of the board layer, which a `config.hpp`
turns on with `#define APP_CONFIG_NO_FRAME_YIELD 1` (no sleep to the next tick after
each frame: half a millisecond per frame, taken from the other tasks of core 0) and
`#define APP_CONFIG_CONTEXT_ARENAS_IN_PSRAM 1` (the scratch memory of the 2D
contexts, some 17 KB per drawing core, out of the internal RAM). See `board::App` in
`components/board/board.hpp`.

## Options of ShapoGFX

Options are set in two places that must agree: `sdkconfig.defaults` (board,
`CONFIG_SHAPOGFX...`, see `$SHAPOGFX_PATH/Kconfig`) and `host/CMakeLists.txt` (preview,
`set(SHAPOGFX... 1 CACHE STRING "" FORCE)` before `add_subdirectory`). For example,
custom shaders need `CONFIG_SHAPOGFX3D_SHADER=y` and `SHAPOGFX3D_SHADER` 1. Delete
`sdkconfig` after changing `sdkconfig.defaults`.

## Things that go wrong on this board

- **Network:** the ESP32-P4 has no radio. These boards reach Wi-Fi through an
  ESP32-C6 / C5 module on the board over SDIO, with `esp_wifi_remote` / `esp_hosted`
  (components of the IDF component registry, not plain `esp_wifi`). The SDIO pins of
  the NANO are not those of Espressif's Function EV board, which `esp_hosted`
  defaults to: take them from Waveshare's documentation of the board, not from
  memory. No network code has been run with this starter: say that yours is untested
  unless it ran on the board.
- **The picture is 640x400, shown at twice the size** (see the top of this file). The
  800x1280 of the panel is not available to the application through this board
  component. Which way the picture is turned is `TURN_CCW` in
  `components/board/board.cpp` (the touch follows it).
- **The panel:** the board component brings up the JD9365 of the 8-DSI-TOUCH-A with
  Waveshare's driver (`waveshare/esp_lcd_jd9365` 2.0.0). The driver picks its init
  sequence by a Kconfig symbol of Waveshare's BSP, which `components/board/Kconfig`
  declares in its place (`CONFIG_BSP_LCD_TYPE_800_1280_8_INCH_A`); without it the
  panel shows only moving horizontal stripes. The 10.1-DSI-TOUCH-A has the same
  controller and size but another sequence and has not been tried. 2 DSI
  lanes at 1500 Mbps, the DSI PHY powered by LDO channel 3 at 2.5 V. The backlight is
  a controller on the panel at I2C address 0x45 (register 0x96, 0..255), the touch a
  GT911 at 0x5D or 0x14, both on the I2C bus at SDA GPIO7, SCL GPIO8
  (`components/board/panel_init.c`). Other Waveshare DSI panels (the 5-inch HX8394,
  the 7-inch ILI9881C) need their driver and timing there instead.
- **The bootloader of ESP-IDF 6.1** for the ESP32-P4 v3 does not fit below the
  partition table at 0x8000 with its default log level (0x6140 bytes of 0x6000):
  `sdkconfig.defaults` sets `CONFIG_BOOTLOADER_LOG_LEVEL_WARN`. Do not take it out.
- **Chip revision:** the build is for the ESP32-P4 v3.1 and later (the ESP-IDF 6.1
  default); a board with a v1.x chip refuses it at boot.
- **Internal RAM with a network.** Wi-Fi through `esp_hosted`, lwIP and TLS take
  internal RAM, and so do the strip buffers, which the board allocates first in
  `board::run()`: a network started before it can leave too little for them (the
  board then puts them in PSRAM, slower (about 3.7 ms more per 480x480 frame on a
  CoreP4X), and says so with
  `board: strip buffer (...) in PSRAM, internal RAM largest block ...`); one started
  in `startServices()` gets what is left. On a CoreP4X with Ethernet, Wi-Fi
  and TLS this was reported to need shorter strips and the 2D context arenas in PSRAM
  (`APP_CONFIG_CONTEXT_ARENAS_IN_PSRAM`). Print
  `heap_caps_get_free_size(MALLOC_CAP_INTERNAL)` and
  `heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)` before and
  after starting the network.
- **Stacks of your own tasks.** `xTaskCreate()` takes the stack from internal RAM
  only, and little may be left once the board and a network are up: a task that does
  not fit is not created, and nothing says so unless the return value is checked
  (reported on a CoreP4X with Ethernet and Wi-Fi: 11 KB free in `startServices()`, a
  12 KB weather task missing). Create service tasks with a stack in PSRAM,
  `xTaskCreatePinnedToCoreWithCaps(..., MALLOC_CAP_SPIRAM)` (`freertos/idf_additions.h`),
  and check that the call returns `pdPASS`. Such a stack must not be used while the
  cache is off, that is during flash writes (NVS, file systems): do those from a task
  with an internal stack.
- **The stack of a task that draws must not be in the LP SRAM** (addresses
  `0x5010xxxx`): ShapoGFX's SIMD kernels fault there (checked on a CoreP4X, the same
  chip: `Store access fault`). ESP-IDF hands out the LP SRAM as internal heap when the
  rest is used up (`CONFIG_ESP_SYSTEM_ALLOW_RTC_FAST_MEM_AS_HEAP`, on by default). The
  board's second drawing task (`draw1`, `DRAW_CORES = 2`) has a static stack in the
  internal SRAM for that reason. A task of your own that draws: create it with a stack
  in PSRAM, which works for drawing (checked on a CoreP4X), or add
  `CONFIG_ESP_SYSTEM_ALLOW_RTC_FAST_MEM_AS_HEAP=n` to `sdkconfig.defaults`.
- **Do not draw into the panel's framebuffer yourself** once the frame loop runs: the
  panel belongs to the board component. Everything on screen goes through `app::draw()`.
- **The watchdog is off** and `update()` / `draw()` run on core 0 (and core 1 with two
  drawing cores). Long work (HTTP, JSON parsing, file access) belongs in its own
  FreeRTOS task, never in `update()` or `draw()`.
