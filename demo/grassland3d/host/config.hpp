#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// grassland3d on the PC (preview) and in the browser

#include <cstddef>

namespace app {

constexpr int DRAW_CORES = 1;
// Rows per strip, as a device with a small transfer buffer draws
constexpr int STRIP_ROWS = 80;
// Keep the scene in two copies, so that update() can build a frame while
// the previous one is drawn (app::Hooks::present). Worth its second arena
// on boards with two cores.
#ifdef GRASSLAND3D_TWO_SCENES
constexpr bool TWO_SCENES = true;
#else
constexpr bool TWO_SCENES = false;
#endif
// The working memory of the 3D renderer (each of the two with TWO_SCENES),
// and whether it is in the fast memory of the board or in the large one
constexpr size_t ARENA_BYTES = 512 * 1024;
constexpr bool ARENA_FAST = false;
// Seconds per frame the detail of the grass adapts to; 0: full detail
constexpr float FRAME_BUDGET = 0.0f;
// Seconds between lines of statistics on the console; 0: none
constexpr float LOG_SECONDS = 0.0f;

}  // namespace app

#endif
