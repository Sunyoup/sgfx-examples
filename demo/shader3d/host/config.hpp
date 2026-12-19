#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// shader3d on the PC (preview) and in the browser

#include <cstddef>

namespace app {

constexpr int DRAW_CORES = 1;
// Rows per strip; 0: the whole screen at once (-s of the preview overrides)
constexpr int STRIP_ROWS = 0;
// The demo's memory: the renderer's arena, its tables and the pictures of
// the buttons, which grow with the screen (this is enough for 720x960)
constexpr size_t POOL_BYTES = 640 * 1024;

}  // namespace app

#endif
