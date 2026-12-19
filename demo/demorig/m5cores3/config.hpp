#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demorig on the M5Stack CoreS3

// Option of the board layer (starter/m5cores3/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame
#define APP_CONFIG_NO_FRAME_YIELD 1

namespace app {

// Both cores draw
constexpr int DRAW_CORES = 2;
// Rows per strip. Each core takes whole strips and has two buffers of its own:
// 8 strips per frame, four buffers of 19.2 KB in internal RAM. (The scene
// is walked once per strip, so fewer, taller strips are better as far as
// the RAM allows.)
constexpr int STRIP_ROWS = 30;

}  // namespace app

#endif
