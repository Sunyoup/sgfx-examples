// demo2d behind the interface of app.hpp: the scene itself is scene.cpp.

#include "app.hpp"

#include <cstdio>

#include "scene.hpp"
#include "shapoco/gfx2d/fonts.hpp"

namespace app {

namespace g2 = shapoco::gfx2d;

namespace {
int screenH = 0;
// Frame rate, every half second
float fpsSince = 0.0f;
int fpsFrames = 0;
char fpsLabel[24] = "";

void drawFpsLabel(g2::Graphics2D &g, int y) {
  g.setTransform(g2::affine2f::translation(0.0f, (float)-y));
  g.setFont(&g2::ShapoSansMono_s08c07);
  const g2::TextMetrics m = g.textMetrics(fpsLabel);
  const int x0 = 2, y0 = screenH - 2 - m.height - 2;
  g.fillRect(x0, y0, m.width + 4, m.height + 2, g2::makeColor(0, 0, 0, 160));
  g.setTextColor(g2::makeColor(255, 255, 255));
  g.drawString(x0 + 2, y0 + 1, fpsLabel);
}
}  // namespace

void setup(int width, int height) {
  screenH = height;
  demo2d::sceneInit(width, height);
}

void update(const Frame &frame) {
  demo2d::sceneUpdate(frame.time);
  if (SHOW_FPS) {
    fpsFrames++;
    if (frame.time - fpsSince >= 0.5f) {
      const int fps10 = (int)((float)fpsFrames / (frame.time - fpsSince) * 10.0f + 0.5f);
      std::snprintf(fpsLabel, sizeof(fpsLabel), "%d.%d fps", fps10 / 10, fps10 % 10);
      fpsFrames = 0;
      fpsSince = frame.time;
    }
  }
}

void draw(g2::Graphics2D &g, int y, int rows, int core) {
  (void)rows, (void)core;
  // The scene places itself by the first row of the strip
  g.resetTransform();
  demo2d::sceneDraw(g, y);
  if (SHOW_FPS) drawFpsLabel(g, y);
}

}  // namespace app
