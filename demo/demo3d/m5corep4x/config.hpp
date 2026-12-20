#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo3d on the M5Stack CoreP4X, on the whole 480x480 panel

// Options of the board layer (starter/m5corep4x/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame
#define APP_CONFIG_NO_FRAME_YIELD 1

namespace app {

// Both cores draw, each with a render context of its own
constexpr int DRAW_CORES = 2;
// Rows per strip: 12 strips per frame, four buffers of 38.4 KB in internal RAM
constexpr int STRIP_ROWS = 40;
// The board takes the strips from buffers of its own, through draw()
constexpr bool STREAM = false;
// Seconds between the demo's lines of statistics on the console
constexpr float LOG_SECONDS = 5.0f;

}  // namespace app

#endif
