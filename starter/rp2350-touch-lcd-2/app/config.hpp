#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// The application's choices that depend on the board (Waveshare
// RP2350-Touch-LCD-2).

namespace app {

// Cores that draw: 1 or 2. With 2, draw() is called on both cores at the
// same time (for different strips, `core` 0 and 1), so it must only read
// what update() prepared. The frame loop of this board is built for two.
constexpr int DRAW_CORES = 2;

// Rows per strip. The board sends the frame as a stream through a ring of 8
// strips, allocated on the heap: 320 * STRIP_ROWS * 2 bytes each, 40,960
// bytes in all with 8 rows (4 to 8 rows are what the ring is meant for; 16
// rows take 81,920 bytes and were not faster in the library's measurements).
constexpr int STRIP_ROWS = 8;

}  // namespace app

#endif
