# ShapoGFX starter: Cheap Yellow Display (ST7789)

A minimal [ShapoGFX](https://github.com/shapoco/shapo-gfx) application for the
Cheap Yellow Display units with the **ST7789** panel (ESP32-2432S028R: ESP32-WROOM-32E
without PSRAM, 320x240 SPI panel in landscape, resistive touch XPT2046), ESP-IDF 5.5.
For the units with the ILI9341 use `starter/cyd`. Copy this directory and write your
application in `app/`.

What differs from `starter/cyd` (in `components/board/panel_spi.cpp`, after the
LovyanGFX setting the unit ran with): SPI mode 3; the ST7789's power and gamma
settings of LovyanGFX's `Panel_ST7789`; the panel's CS goes low only after the SPI
is up and its clock rests (selected before, the panel counted the first edge as a bit
and took nothing: a white screen); the default orientation MADCTL `MX | MY`
(landscape `MV | MY`) and BGR; the calibration kept in NVS namespace `cyd7789`.

The sample application shows a turning cube and torus (3D) under a clock in outlined
text (2D), drawn in strips of 8 rows that the SPI driver sends to the panel by DMA
from a ring of 8 strips (41 KB). The panel driver, the touch calibration and the
frame loop are ported from `example/cyd` of ShapoGFX 1.26.0. Run on a unit with the
ST7789 on 2026-12-23 (ESP-IDF 5.5.5): 31.9 fps on one core, which is the bound of
the SPI clock of 40 MHz (about 32 full frames per second); 183 KB of RAM free in the
frame loop, largest block 92 KB. The calibration found that unit not inverted, BGR.

```sh
export SHAPOGFX_PATH=/path/to/shapo-gfx   # a clone of the library

./preview.sh -t 3 out.png   # the frame at 3 seconds as a PNG, on the PC (no board)
./preview.sh -h             # see host/main.cpp for the options (-n, -i, -g, -a, -p, -b, -c, -s, -z, -x, -o)
./build.sh                  # the firmware (ESP-IDF from $IDF_PATH, default ~/esp/esp-idf)
./run.sh [PORT]             # build and flash (the CH340 is /dev/ttyUSB0 on most Linux machines)
./monitor.sh [PORT]         # serial log: frame rate and time per frame
```

The first start asks to calibrate the screen and the touch panel (orientation, three
crosses to tap, color order: these differ between units of this board) and keeps the
result in NVS. Keep a finger on the screen during a reset to calibrate again.

| Path | What |
|---|---|
| `app/` | The application (`setup`, `update`, `draw`); ShapoGFX and standard C++ only |
| `main/` | Entry point on the board; Wi-Fi and other board services go here |
| `host/` | Entry point of the PC preview, which writes PNG files |
| `web/` | The same application for a browser: `make -C web` (Emscripten) writes a page into `web/site/` |
| `components/board/` | Panel (SPI, strip ring), touch and its calibration, frame loop (with the optional hooks of `app.hpp`: console commands, `present`, `frameRect`, stream rendering) |

[AGENTS.md](AGENTS.md) has the rules of the application code and the pitfalls of the
board, written for coding agents and useful to people as well.
