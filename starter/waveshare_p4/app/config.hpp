#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// The application's choices that depend on the board (Waveshare ESP32-P4
// with the 8-DSI-TOUCH-A panel).

namespace app {

// Cores that draw: 1 or 2. With 2, draw() is called on both cores at the
// same time (for different strips, `core` 0 and 1), so it must only read
// what update() prepared.
constexpr int DRAW_CORES = 1;

// Rows of the 640x400 frame per strip. The board allocates the strip
// buffers in internal RAM: 640 * STRIP_ROWS * 2 bytes each, two per drawing
// core. With 20 rows that is 25.6 KB each: 51.2 KB with one drawing core,
// 102.4 KB with two, and 20 strips per frame.
constexpr int STRIP_ROWS = 20;

}  // namespace app

#endif
