#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// The application's choices that depend on the board (Cheap Yellow Display,
// ESP32-2432S028R).

namespace app {

// Cores that draw: 1 or 2. With 2, draw() is called on both cores at the
// same time (for different strips, `core` 0 and 1), so it must only read
// what update() prepared. The second core costs RAM, which is scarce here:
// its 2D context (about 18 KB) and the stack of its task (8 KB).
constexpr int DRAW_CORES = 1;

// Rows per strip. The board keeps a ring of strips in internal RAM, 64 rows
// of the picture in all: 320 * STRIP_ROWS * 2 bytes per strip, times
// max(64 / STRIP_ROWS, DRAW_CORES + 1) strips. 8 rows: 8 strips of 5120
// bytes, 40960 bytes (the size measured with ShapoGFX's demo3d on this
// board: as fast as two strips of 80 rows, 102 KB). 4 rows: 16 strips, the
// same RAM. 40 rows: 2 strips of 25600 bytes, 51200 bytes.
constexpr int STRIP_ROWS = 8;

}  // namespace app

#endif
