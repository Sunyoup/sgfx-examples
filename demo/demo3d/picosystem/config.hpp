#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo3d on the Pimoroni PicoSystem, as ShapoGFX 1.26.0's
// example/picosystem/demo3d ran it: 240x240, both cores with a render
// context each. Any button goes on to the next scene.

namespace app {

constexpr int DRAW_CORES = 2;
// The board's ring of 6 strips of 8 rows (23 KB): the frame takes longer to
// draw than to send, so more strips would not help
constexpr int STRIP_ROWS = 8;
// The renderer takes the strips from the board's queue itself
// (Graphics3D::beginStream())
constexpr bool STREAM = true;
// Seconds between the demo's lines of statistics on the console (the scene,
// the arena); the board prints the frame rate and the times itself
constexpr float LOG_SECONDS = 5.0f;

}  // namespace app

// Board options (starter/picosystem/main/main.cpp).
// A button is a tap
#define APP_CONFIG_BUTTONS_TAP 1
// The 2D contexts without an arena (the overlay is text, a rectangle and a
// picture): the renderer's arena needs the RAM
#define APP_CONFIG_ARENA2D_BYTES -1

// The renderer's arena: 80 KB instead of the demo's 104 KB (app/app.cpp),
// what this board has left beside the strips
#define DEMO3D_ARENA_BYTES (80 * 1024)

#endif
