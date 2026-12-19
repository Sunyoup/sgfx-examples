#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// The application's choices that depend on the board (Pimoroni PicoSystem).

namespace app {

// Cores that draw: 1 or 2. With 2, draw() is called on both cores at the
// same time (for different strips, `core` 0 and 1), so it must only read
// what update() prepared. The frame loop of this board is built for two.
constexpr int DRAW_CORES = 2;

// Rows per strip. The board sends the frame as a stream through a ring of 6
// strips, allocated on the heap: 240 * STRIP_ROWS * 2 bytes each, 23,040
// bytes in all with 8 rows. RAM is what this board is short of (264 KB for
// everything): 4 rows halve the ring, 16 rows double it.
constexpr int STRIP_ROWS = 8;

}  // namespace app

#endif
