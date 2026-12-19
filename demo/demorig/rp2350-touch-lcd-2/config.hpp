#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demorig on the Waveshare RP2350-Touch-LCD-2, as ShapoGFX 1.26.0's
// example/rp2350-touch-lcd-2/demorig ran it: 320x240, the zoom and
// antialiasing buttons, scrolling by touch.

namespace app {

// Both cores draw every strip: core 0 its upper half, core 1 the lower
constexpr int DRAW_CORES = 2;
// Two buffers of 60 rows that take turns (38 KB each)
constexpr int STRIP_ROWS = 60;

}  // namespace app

// Board options (starter/rp2350-touch-lcd-2/board/board.hpp)
#define APP_CONFIG_STRIPS 2
// Each core's 2D arena: the antialiased drawing keeps edges and coverage
// there
#define APP_CONFIG_ARENA2D_BYTES 16384

#endif
