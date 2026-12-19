#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo2d on the PC (preview) and in the browser

namespace app {

constexpr int DRAW_CORES = 1;
// Rows per strip; 0: the whole screen at once (-s of the preview overrides)
constexpr int STRIP_ROWS = 0;
// The frame rate in the bottom left corner (the boards show it; the web
// page has its own)
constexpr bool SHOW_FPS = false;

}  // namespace app

#endif
