#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo3d on the Waveshare RP2350-Touch-LCD-2, as ShapoGFX 1.26.0's
// example/rp2350-touch-lcd-2/demo3d ran it: 320x240, both cores, one render
// context each. A touch goes on to the next scene.

namespace app {

constexpr int DRAW_CORES = 2;
// A ring of 8 strips of 8 rows (40 KB): as fast as two strips of 80 rows
// (100 KB; -1 to +6%), which leaves about 60 KB more heap. With less the
// cores wait for the panel where the picture is quick to draw (4 strips of
// 4 rows: 3 to 14% slower)
constexpr int STRIP_ROWS = 8;
// The strips of the ring are drawn through draw(), as the port this comes
// from did (not by the renderer's stream)
constexpr bool STREAM = false;
// Seconds between the demo's lines of statistics on the console (the scene,
// the arena); the board prints the frame rate and the times itself
constexpr float LOG_SECONDS = 5.0f;

}  // namespace app

// Board options (starter/rp2350-touch-lcd-2/board/board.hpp)
#define APP_CONFIG_STRIPS 8
// The 2D contexts without an arena: the overlay is text, a rectangle and a
// picture
#define APP_CONFIG_ARENA2D_BYTES -1

#endif
