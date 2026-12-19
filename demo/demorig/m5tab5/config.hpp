#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demorig on the M5Stack Tab5

// Option of the board layer (starter/m5tab5/components/board/board.hpp):
// the frame loop does not sleep to the next tick after each frame
#define APP_CONFIG_NO_FRAME_YIELD 1

namespace app {

// Both cores draw
constexpr int DRAW_CORES = 2;
// Rows per strip. Each core takes whole strips of the 640x360 frame and has
// two buffers of its own: 12 strips per frame, four buffers of 38.4 KB in
// internal RAM. (The scene is walked once per strip, so fewer, taller
// strips are better as far as the RAM allows.)
constexpr int STRIP_ROWS = 30;

}  // namespace app

#endif
