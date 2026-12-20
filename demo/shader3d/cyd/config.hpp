#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// shader3d on the Cheap Yellow Display (ESP32, 320 x 240 in landscape)

#include <cstddef>

namespace app {

// Both cores draw
constexpr int DRAW_CORES = 2;
// Strips of 32 rows: one is drawn while the other goes to the panel
constexpr int STRIP_ROWS = 32;
// The demo's memory: the renderer's arena (80 KB) and, at 320 x 240, 93 KB
// of tables, mesh and the tiles of the buttons, in two blocks. The first has
// to fit the largest piece of the ESP32's RAM that the strips leave, 139264
// bytes with the heap's own overhead; the second comes from another piece
// (111 KB before it).
constexpr size_t POOL_BYTES = 132 * 1024;

}  // namespace app

#define SHADER3D_POOL2_BYTES (52 * 1024)

// Options of the starter's board layer (starter/cyd/main/main.cpp,
// components/board/board.hpp)
// Two strips, each drawn by both cores taking turns at 4 rows of it
#define APP_CONFIG_STRIPS 2
#define APP_CONFIG_TURN_ROWS 4
// Per core: the 2D context's state stack and scratch memory
#define APP_CONFIG_ARENA2D_BYTES 8192
// Nothing else runs on this board: no tick of sleep between frames
#define APP_CONFIG_NO_FRAME_YIELD 1

#endif
