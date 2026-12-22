#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo3d on the Cheap Yellow Display with the ST7789 panel (ESP32, 320 x 240
// in landscape)

namespace app {

// Both cores draw
constexpr int DRAW_CORES = 2;
// The ring: 8 strips of 8 rows, 64 rows of the picture, 41 KB. What it holds
// is how far the cores may draw ahead of the transfer where the picture is
// quick to draw, and how much of a frame goes out while the next is built:
// with less the cores wait for the panel (4 strips of 4 rows, 10 KB: 2 to
// 13% slower), with these the frame rate is that of two strips of 80 rows
// (102 KB)
constexpr int STRIP_ROWS = 8;
// Stream rendering: the renderer takes the strips from the board's queue
// itself (Graphics3D::beginStream())
constexpr bool STREAM = true;
// Seconds between the demo's lines of statistics on the console
constexpr float LOG_SECONDS = 2.0f;

}  // namespace app

// Options of the starter's board layer (starter/cyd_st7789/main/main.cpp,
// components/board/board.hpp)
#define APP_CONFIG_STRIPS 8
// The overlay of the demo (text, fades) needs no state stack and no scratch
// memory: 36 KB of RAM stay free
#define APP_CONFIG_ARENA2D_BYTES (-1)
// Nothing else runs on this board: no tick of sleep between frames
#define APP_CONFIG_NO_FRAME_YIELD 1

#endif
