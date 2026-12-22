# ShapoGFX starter: Waveshare ESP32-P4 with the 8-DSI-TOUCH-A panel

A minimal [ShapoGFX](https://github.com/shapoco/shapo-gfx) application for the
Waveshare ESP32-P4-NANO and ESP32-P4-WIFI6-DB (ESP32-P4 v3.x, 32 MB PSRAM) with the
Waveshare 8-DSI-TOUCH-A panel (800x1280 MIPI-DSI, JD9365, GT911 touch), ESP-IDF 6.1.
Copy this directory and write your application in `app/`.

The application draws a frame of **640x400** pixels in landscape, which the board
shows at twice the size on the portrait panel, turned a quarter counter-clockwise
(hold the board turned a quarter clockwise from portrait; `TURN_CCW` in
`components/board/board.cpp` turns it the other way). Touch positions are in those
frame pixels too.

The sample application shows a turning cube and torus (3D) under a clock in outlined
text (2D), drawn in strips of 20 rows that the PPA scales into the panel's
framebuffer, with one drawing core or two (`DRAW_CORES` in `app/config.hpp`).
Checked on 2026-12-23 on an ESP32-P4-WIFI6-DB (chip v3.2, 32 MB flash): 69 fps with
one drawing core.

No Waveshare BSP and no LVGL: the board component brings the panel up with
`esp_lcd` and Waveshare's JD9365 driver, and the touch with the GT911 driver, with
the pins and values of Waveshare's BSP for these boards.

```sh
export SHAPOGFX_PATH=/path/to/shapo-gfx   # a clone of the library
export IDF_PATH=/path/to/esp-idf-v6.1     # the scripts default to ~/esp/esp-idf

./preview.sh -t 3 out.png   # the frame at 3 seconds as a PNG, on the PC (no board)
./preview.sh -h             # see host/main.cpp for the options (-n, -i, -g, -a, -p, -b, -c, -s, -z, -x, -o)
./build.sh                  # the firmware
./run.sh [PORT]             # build and flash
./monitor.sh [PORT]         # serial log: frame rate and time per frame
```

The USB-C port goes to the ESP32-P4's UART0 through a CH343 (`/dev/ttyACM0` on
Linux), 115200 baud.

| Path | What |
|---|---|
| `app/` | The application (`setup`, `update`, `draw`); ShapoGFX and standard C++ only |
| `main/` | Entry point on the board; Wi-Fi and other board services go here |
| `host/` | Entry point of the PC preview, which writes PNG files |
| `web/` | The same application for a browser: `make -C web` (Emscripten) writes a page into `web/site/` |
| `components/board/` | Panel and touch bring-up, frame loop, panel output, console lines for `app::hooks.command` |

[AGENTS.md](AGENTS.md) has the rules of the application code and the pitfalls of the
board, written for coding agents and useful to people as well.
