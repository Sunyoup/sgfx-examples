#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo2d on the Waveshare RP2350-Touch-LCD-2: the compact (320x240) layout
// of the scene, as ShapoGFX 1.26.0's example/rp2350-touch-lcd-2/demo2d ran it.

namespace app {

// Both cores draw every strip: core 0 its upper half, core 1 the lower
constexpr int DRAW_CORES = 2;
// Two buffers of 60 rows that take turns (38 KB each)
constexpr int STRIP_ROWS = 60;
// The frame rate in the bottom left corner
constexpr bool SHOW_FPS = true;

}  // namespace app

// Board options (starter/rp2350-touch-lcd-2/board/board.hpp)
#define APP_CONFIG_STRIPS 2
// The scene takes no input: the touch controller is not read
#define APP_CONFIG_TOUCH 0
// Each core's 2D arena (state stack and scratch memory)
#define APP_CONFIG_ARENA2D_BYTES 4096

#endif
