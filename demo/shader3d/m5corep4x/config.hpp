#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// shader3d on the M5Stack CoreP4X, on the whole 480x480 panel

#include <cstddef>

// Options of the board layer (starter/m5corep4x/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame
#define APP_CONFIG_NO_FRAME_YIELD 1

namespace app {

// Both cores draw, each with a render context of its own
constexpr int DRAW_CORES = 2;
// Rows per strip: 12 strips per frame, four buffers of 38.4 KB in internal RAM
constexpr int STRIP_ROWS = 40;
// The demo's memory: the renderer's arena (80 KB) and, at 480x480, 99 KB of
// tables, mesh and the tiles of the buttons. After the strips the internal
// RAM has no piece this large and it goes to PSRAM, which costs nothing
// here: in internal RAM (with strips of 8 rows) the frame took as long.
constexpr size_t POOL_BYTES = 192 * 1024;

}  // namespace app

#endif
