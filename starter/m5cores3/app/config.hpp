#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// The application's choices that depend on the board (M5Stack CoreS3).

namespace app {

// Cores that draw: 1 or 2. With 2, draw() is called on both cores at the
// same time (for different strips, `core` 0 and 1), so it must only read
// what update() prepared.
constexpr int DRAW_CORES = 1;

// Rows per strip. The board allocates the strip buffers in internal RAM,
// which is the scarce memory of the ESP32-S3: 320 * STRIP_ROWS * 2 bytes
// each, two per drawing core. With 20 rows that is 12.8 KB each: 25.6 KB
// with one drawing core, 51.2 KB with two, and 12 strips per frame. More
// rows mean fewer calls of draw() per frame and less RAM for the application.
constexpr int STRIP_ROWS = 20;

}  // namespace app

#endif
