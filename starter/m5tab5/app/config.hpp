#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// The application's choices that depend on the board (M5Stack Tab5).

namespace app {

// Cores that draw: 1 or 2. With 2, draw() is called on both cores at the
// same time (for different strips, `core` 0 and 1), so it must only read
// what update() prepared.
constexpr int DRAW_CORES = 1;

// Rows of the 640x360 frame per strip. The board allocates the strip
// buffers in internal RAM: 640 * STRIP_ROWS * 2 bytes each, two per drawing
// core. With 30 rows that is 38.4 KB each: 76.8 KB with one drawing core,
// 153.6 KB with two, and 12 strips per frame.
constexpr int STRIP_ROWS = 30;

}  // namespace app

#endif
