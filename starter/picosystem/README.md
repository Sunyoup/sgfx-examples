# ShapoGFX starter: Pimoroni PicoSystem

A minimal [ShapoGFX](https://github.com/shapoco/shapo-gfx) application for the
[Pimoroni PicoSystem](https://shop.pimoroni.com/products/picosystem) (RP2040 without
FPU, 264 KB RAM, 240x240 ST7789 SPI panel, D-pad and A / B / X / Y buttons), plain
Pico SDK 2.3 or later (the PicoSystem SDK is not used). Copy this directory and write
your application in `app/`.

The sample application shows a turning cube and torus (3D, in the library's
fixed-point build) under a clock in outlined text (2D), drawn by both cores in strips
of 8 rows that a DMA channel streams to the panel through a ring of 6 buffers; the
direction buttons tilt the camera. The board code (`board/`) is that of ShapoGFX 1.26.0's
`example/picosystem/demo3d/`, which ran on the board; this starter itself has been
built and previewed, and not yet run on the board (2026-12-19).

```sh
export SHAPOGFX_PATH=/path/to/shapo-gfx   # a clone of the library

./preview.sh -t 3 out.png   # the frame at 3 seconds as a PNG, on the PC (no board)
./preview.sh -b LU out.png  # with buttons held; -h lists the options (host/main.cpp)
./build.sh                  # build/app.uf2 and app.elf (Pico SDK from $PICO_SDK_PATH, default ~/pico/pico-sdk)
./run.sh                    # build and write through a CMSIS-DAP debug probe (OpenOCD)
./monitor.sh [SECONDS]      # log through the probe (RTT): frame rate and time per frame
```

Without a debug probe: hold X while switching the PicoSystem on and copy
`build/app.uf2` to the drive that appears (the log is then out of reach).

| Path | What |
|---|---|
| `app/` | The application (`setup`, `update`, `draw`); ShapoGFX and standard C++ only |
| `main/` | Entry point on the board; board services (timers, the piezo, the clock) go here |
| `host/` | Entry point of the PC preview, which writes PNG files |
| `web/` | The same application for a browser: `make -C web` (Emscripten) writes a page into `web/site/` |
| `board/` | Clock, panel, buttons, frame loop (also the optional `app::hooks`: console commands, partial frames, stream rendering) |

[AGENTS.md](AGENTS.md) has the rules of the application code and the pitfalls of the
board, written for coding agents and useful to people as well.
