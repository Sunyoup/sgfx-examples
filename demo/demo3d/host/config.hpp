#ifndef APP_CONFIG_HPP
#define APP_CONFIG_HPP

// demo3d on the PC (preview) and in the browser

namespace app {

constexpr int DRAW_CORES = 1;
// Rows per strip; 0: the whole screen at once (-s of the preview overrides)
constexpr int STRIP_ROWS = 0;
// Stream rendering: the renderer takes strips from the board's queue
// (boards with a StripQueue; see app::Hooks)
#ifdef DEMO3D_STREAM
constexpr bool STREAM = true;
#else
constexpr bool STREAM = false;
#endif
// Seconds between lines of statistics on the console; 0: none
constexpr float LOG_SECONDS = 0.0f;

}  // namespace app

#endif
