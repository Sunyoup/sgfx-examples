# shader3d

Live: <https://shapoco.github.io/sgfx-examples/shader3d/>

Custom shaders (see [Custom
shaders](https://github.com/shapoco/shapo-gfx/blob/main/spec/10_custom_shaders.md); built with `SHAPOGFX3D_SHADER=1`) on a cube, a sphere or a torus that turns
before a checkerboard: none, water, ice, rock, metal, grass, scales, lava, toon and
wood, without any picture. Buttons choose the model (top, the frame rate below
them) and the shader (bottom);
their pictures are drawn at start-up by the same renderer and shaders. A drag on the
model turns it, which stops its own turning until 3 seconds after the release; a drag on
the arrow moves the parallel light over the half sphere on the viewer's side, so that the
arrow never hides behind the model. The browser page takes `?screen=WxH` (default
360 x 480; upright, at least 180 x 240 and with h >= 1.25 w).
The vertex shader sends the normal in place of the color. The span shader
recovers the point in model space from the screen position and the depth, exactly every
4 or 8 pixels and linearly in between (`eachPixel()`), so patterns are functions of the point,
made of one 16^3 table of smooth noise that also returns its slope (`Field`, in integers), and need no
texture coordinates. Noise that is large on the screen is computed every 4 pixels only
and interpolated along with the point. Grass and scales ask a formula of the model instead
(`models.hpp`: normal, height over the surface, coordinates on it, rows of scales).
Ice computes the color of the checkerboard where the refracted line of sight meets it, so
it reads no pixels and works in bands. Grass blows the mesh up by the height of the blades
and follows the line of sight through a 128 x 128 height map of blades; pixels that
miss are left out (`BlendMode::ALPHA`), which gives the outline blades too. The outline of
toon is the model blown up by a vertex shader, inside out and in one color. The sphere
mesh is a cube of 8 x 8 quads per face (6 x 6 on screens under 300 pixels) pushed out to
the sphere, so it has no poles; only the chosen model has a mesh in memory.
The demo takes 80 KB for the arena of the renderer and, at 240 x 320, 69 KB for the rest
(pictures, mesh, tables), in up to four blocks (`Demo::addMemory()`).

## Commands

Lines for `app::hooks.command`: `-x` of the preview, `?x=` of the web page, the serial
console of a board.

| Command | |
|---|---|
| `model N` | 0 cube, 1 sphere, 2 torus |
| `shader N` | 0 to 9, in the order of the buttons |
| `light X,Y,Z` | the direction of the light |
| `stats` | prints the renderer's statistics |

## Running it

Everything needs `SHAPOGFX_PATH`, the path of a ShapoGFX checkout (1.26 or newer).

| Target | Directory | Build |
|---|---|---|
| PC preview (PNG files) | `host/` | `./preview.sh -t 3 shot.png` (the options: [starter/common](../../starter/common/README.md)) |
| Browser (WebAssembly) | `web/` | `make -C web` writes `docs/shader3d/shader3d.wasm`, the page of the live demo; `make -C web check` runs it in Node |
| Waveshare RP2350-Touch-LCD-2 | `rp2350-touch-lcd-2/` | `./build.sh`, `./run.sh` (picotool), `./monitor.sh` (Pico SDK) |
| Cheap Yellow Display (ESP32-2432S028R) | `cyd/` | `./build.sh`, `./run.sh PORT`, `./monitor.sh PORT` (ESP-IDF 5.5) |

The application is `app/` behind the interface of the [starters](../../starter/)
(`app::setup()`, `update()`, `draw()` and the optional `app::hooks`); a target is a
`config.hpp` and a build file, and takes its board layer and `main.cpp` from the
starter of its board.

A target's `config.hpp` sets `POOL_BYTES`, the memory of the demo (the renderer's
arena and the pool of the models).

## Waveshare RP2350-Touch-LCD-2

Upright at 240 x 320 (`APP_CONFIG_PORTRAIT 1`): two strips of 32 rows that take turns,
both cores taking turns at 4 rows of a strip (`APP_CONFIG_TURN_ROWS 4`); only the rows
with the model are drawn and sent every frame (`app::hooks.frameRows`), the rest after
a selection. The code of the renderer and of the shaders is in RAM
(`SHADER3D_CODE_IN_RAM`, on by default). Measured on 2026-12-19 with the model and the
shader it starts with: 28.3 fps (the port in ShapoGFX 1.26.0: 28.8 to 29.5).

## Cheap Yellow Display

ESP32 at 240 MHz, no PSRAM, 240 x 320 SPI panel used upright, resistive touch.
Orientation, touch and colors differ between units, so the
first start (or one with a finger on the screen) asks for a calibration, kept in NVS.
Strips of 32 rows go out by SPI DMA at 40 MHz while the next one is drawn, both cores
taking turns at 4 rows of it; only the 174 rows with the model are drawn and sent every
frame, the rest after a selection. The FPU of the ESP32 has no division or root, only
first approximations of them, which `inverse()` and `inverseSqrt()` refine
(`app/common.hpp`). Frames per second on the sphere (the port in ShapoGFX 1.26.0, before it moved here; this project was built but not run): none 42, water
21, ice 19, rock 23, metal 28, grass 18, scales 25, lava 25, toon 33, wood 26; the
slowest is grass on the torus, 13. The noise and the tables of the shaders are kept in
internal RAM (`cyd/main/linker.lf`): in flash they can push a
shader out of the cache at every pixel, which made a frame ten times as long.
