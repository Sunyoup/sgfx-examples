#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// grassland3d on the M5Stack CoreP4X

#include <cstddef>

// Options of the board layer (starter/m5corep4x/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame
#define APP_CONFIG_NO_FRAME_YIELD 1

namespace app {

// Both cores draw, each with a render context of its own
constexpr int DRAW_CORES = 2;
// Rows per strip: 12 strips per frame, four buffers of 38.4 KB in internal RAM
constexpr int STRIP_ROWS = 40;
// The scene in two copies: core 0 builds the next frame while core 1 draws
// the one presented, then joins the drawing (app::Hooks::present)
constexpr bool TWO_SCENES = true;
// Each of the two renderer arenas, in PSRAM (through the 256 KB L2 cache it costs the
// same as internal RAM here); the scene's object and the 2D contexts are in
// internal RAM
constexpr size_t ARENA_BYTES = 512 * 1024;
constexpr bool ARENA_FAST = false;
// Seconds per frame the detail of the grass adapts to
constexpr float FRAME_BUDGET = 1.0f / 20.0f;
// Seconds between lines of statistics on the console
constexpr float LOG_SECONDS = 2.0f;

}  // namespace app

#endif
