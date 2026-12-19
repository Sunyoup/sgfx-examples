# ShapoGFX starter: Waveshare RP2350-Touch-LCD-2

A minimal [ShapoGFX](https://github.com/shapoco/shapo-gfx) application for the
[Waveshare RP2350-Touch-LCD-2](https://www.waveshare.com/wiki/RP2350-Touch-LCD-2)
(RP2350, 2-inch ST7789 SPI panel used as 320x240, CST816 touch), Pico SDK 2.3 or
later. Copy this directory and write your application in `app/`.

The sample application shows a turning cube and torus (3D) under a clock in outlined
text (2D), drawn by both cores in strips of 8 rows that a DMA channel streams to the
panel through a ring of 8 buffers. The board code (`board/`) is that of the demos in
ShapoGFX 1.26.0's `example/rp2350-touch-lcd-2/`. Run on the board on 2026-12-19: 42.8
frames per second with both cores drawing.

```sh
export SHAPOGFX_PATH=/path/to/shapo-gfx   # a clone of the library

./preview.sh -t 3 out.png   # the frame at 3 seconds as a PNG, on the PC (no board)
./preview.sh -h             # see host/main.cpp for the options (-n, -i, -g, -a, -p, -b, -c, -s, -z, -x, -o)
./build.sh                  # build/app.uf2 (Pico SDK from $PICO_SDK_PATH, default ~/pico/pico-sdk)
./run.sh                    # build and flash with picotool (or copy build/app.uf2 to the RPI-RP2 drive)
./monitor.sh [PORT] [SECS]  # log over USB: frame rate and time per frame (needs pyserial)
```

| Path | What |
|---|---|
| `app/` | The application (`setup`, `update`, `draw`); ShapoGFX and standard C++ only |
| `main/` | Entry point on the board; board services (timers, sensors, the clock) go here |
| `host/` | Entry point of the PC preview, which writes PNG files |
| `web/` | The same application for a browser: `make -C web` (Emscripten) writes a page into `web/site/` |
| `board/` | Clocks, panel, touch, frame loop (also the optional `app::hooks`: console commands, partial frames, stream rendering), diagnostics, the board header with the pins |

[AGENTS.md](AGENTS.md) has the rules of the application code and the pitfalls of the
board, written for coding agents and useful to people as well.
