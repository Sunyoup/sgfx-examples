#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// shader3d on the M5Stack CoreS3 (320x240)

#include <cstddef>

// Options of the board layer (starter/m5cores3/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame
#define APP_CONFIG_NO_FRAME_YIELD 1

namespace app {

// Both cores draw, each with a render context of its own
constexpr int DRAW_CORES = 2;
// Rows per strip: 15 strips per frame, four buffers of 10 KB in internal RAM
constexpr int STRIP_ROWS = 16;
// The demo's memory: the renderer's arena (80 KB) and, at 320x240, 95 KB of
// tables, mesh and the tiles of the buttons, in two blocks. The first (in
// internal RAM) takes the arena, the mesh and the noise, the second (in
// PSRAM: the internal RAM has no piece for it) the tiles of the buttons.
// All in PSRAM, the frame took 2% longer.
constexpr size_t POOL_BYTES = 112 * 1024;

}  // namespace app

#define SHADER3D_POOL2_BYTES (64 * 1024)

#endif
