#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// shader3d on the Cheap Yellow Display (ESP32, 240 x 320 upright)

#include <cstddef>

namespace app {

// Both cores draw
constexpr int DRAW_CORES = 2;
// Strips of 32 rows: one is drawn while the other goes to the panel
constexpr int STRIP_ROWS = 32;
// The demo's memory, one block: the renderer's arena (80 KB) and, at
// 240 x 320, 73080 bytes of tables, mesh and pictures of the buttons. It
// has to fit the largest piece of the ESP32's RAM, about 180 KB less the
// program's static data, which the ESP-IDF's heap leaves whole for it (the
// smaller pieces are used first).
constexpr size_t POOL_BYTES = 156 * 1024;

}  // namespace app

// Options of the starter's board layer (starter/cyd/main/main.cpp,
// components/board/board.hpp)
#define APP_CONFIG_PORTRAIT 1
// Two strips, each drawn by both cores taking turns at 4 rows of it
#define APP_CONFIG_STRIPS 2
#define APP_CONFIG_TURN_ROWS 4
// Per core: the antialiased rings of the buttons
#define APP_CONFIG_ARENA2D_BYTES 8192
// Nothing else runs on this board: no tick of sleep between frames
#define APP_CONFIG_NO_FRAME_YIELD 1

#endif
