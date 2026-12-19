#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// shader3d on the Waveshare RP2350-Touch-LCD-2, as ShapoGFX 1.26.0's
// example/rp2350-touch-lcd-2/shader3d ran it: the upright screen (240x320),
// both cores with a render context each. Only the rows with the model are
// drawn and sent every frame, the buttons after a selection
// (app::hooks.frameRows).

#include <cstddef>

namespace app {

constexpr int DRAW_CORES = 2;
// Two buffers of 32 rows that take turns (15 KB each)
constexpr int STRIP_ROWS = 32;
// The demo's memory: the renderer's arena (shader3d::Demo::ARENA_BYTES,
// 80 KB) and 96 KB for the demo's tables and button pictures
constexpr size_t POOL_BYTES = (80 + 96) * 1024;

}  // namespace app

// Board options (starter/rp2350-touch-lcd-2/board/board.hpp)
#define APP_CONFIG_PORTRAIT 1
#define APP_CONFIG_STRIPS 2
// The cores take 4 rows of a strip at a time: the model fills some rows of
// a strip more than others
#define APP_CONFIG_TURN_ROWS 4
// Each core's 2D arena: the antialiased rings
#define APP_CONFIG_ARENA2D_BYTES 8192

#endif
