#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// grassland3d on the M5Stack CoreS3

#include <cstddef>

// Options of the board layer (starter/m5cores3/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame,
// the 2D contexts leave the internal RAM to the arenas,
#define APP_CONFIG_NO_FRAME_YIELD 1
#define APP_CONFIG_CONTEXT_ARENAS_IN_PSRAM 1
// The two renderer arenas (ARENA_BYTES below) are taken before the strip
// buffers: after them, the second one would not fit in internal RAM
#define APP_CONFIG_RESERVED_BYTES (96 * 1024)
#define APP_CONFIG_RESERVED_BLOCKS 2

namespace app {

// Both cores draw, each with a render context of its own
constexpr int DRAW_CORES = 2;
// Rows per strip: 15 strips per frame, four buffers of 10 KB in internal RAM
constexpr int STRIP_ROWS = 16;
// The scene in two copies: core 0 builds the next frame while core 1 draws
// the one presented, then joins the drawing (app::Hooks::present)
constexpr bool TWO_SCENES = true;
// Each of the two renderer arenas in internal RAM: with them in the quad
// PSRAM, sorting 1100 triangles alone took 12 ms instead of 0.4. Room for
// 84 KB of triangles; a simulated hour of shots took 79 KB at most. The
// scene's object goes to PSRAM then
constexpr size_t ARENA_BYTES = 96 * 1024;
constexpr bool ARENA_FAST = true;
// Seconds per frame the detail of the grass adapts to
constexpr float FRAME_BUDGET = 1.0f / 15.0f;
// Seconds between lines of statistics on the console
constexpr float LOG_SECONDS = 2.0f;

}  // namespace app

#endif
