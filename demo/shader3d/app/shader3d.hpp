#ifndef SHADER3D_SHADER3D_HPP
#define SHADER3D_SHADER3D_HPP

// shader3d: a model in the middle of the screen, drawn with one of several
// custom shaders. Buttons choose the model (a column on the left) and the
// shader (two columns on the right), a drag on the model turns it, a drag on
// the arrow moves the light. Depends
// on ShapoGFX only, built with SHAPOGFX3D_SHADER=1.
//
//   Demo demo;
//   demo.addMemory(pool, poolBytes);  // in up to 4 blocks
//   demo.init(w, h);
//   every frame:
//     demo.pointerDown / pointerMove / pointerUp as the input arrives
//     demo.update(seconds);
//     demo.draw(g, 0);          // the whole screen, or
//     demo.draw(gBand, bandY);  // one band of it per call
//
// Laid out for a landscape screen of 320 x 240 pixels or more, at least
// 1.25 times as wide as high.

#include "common.hpp"
#include "models.hpp"
#include "shaders.hpp"

namespace shader3d {

class Demo {
 public:
  static constexpr size_t ARENA_BYTES = 80 * 1024;

  // Memory to work in, before init(): ARENA_BYTES in one piece for the
  // renderer, 16 KB in one piece for a table, and more the larger the screen
  void addMemory(void *mem, size_t bytes) { pool_.add(mem, bytes); }
  // False when the memory is too small. renderContexts: calls of draw() that
  // may run at the same time.
  bool init(int width, int height, int renderContexts = 1);

  // One pointer, in pixels of the screen
  void pointerDown(int x, int y);
  void pointerMove(int x, int y);
  void pointerUp();

  // Advance to time t (seconds, increasing) and build the scene
  void update(float t);
  // Draw the part of the screen that g's target holds: its first pixel is
  // the screen's (bandX, bandY). The target is RGB565_SWAPPED or RGB565.
  void draw(g2::Graphics2D &g, int bandX, int bandY, int renderContext = 0);

  // What can differ from the frame before, after update(): columns [left,
  // right) of rows [top, bottom), which come in as the whole screen. Only
  // the model moves with every frame, inside a square that holds every
  // model at any angle (the same one for all of them). The rest changes
  // after init(), a selection or a move of the light (the whole screen) and
  // when the frame rate shown changes (the rows above the square too).
  void frameRect(int &left, int &top, int &right, int &bottom);

  ModelId model() const { return model_; }
  ShaderId shader() const { return shader_; }
  void select(ModelId m) {
    if (m != model_) staleTiles_ |= 1u << (int)model_ | 1u << (int)m;
    model_ = m, controlsChanged_ = true;
  }
  void select(ShaderId s) {
    if (s != shader_) staleTiles_ |= 1u << (MODEL_COUNT + (int)shader_) | 1u << (MODEL_COUNT + (int)s);
    shader_ = s, controlsChanged_ = true;
  }
  // Towards the light: x to the right, y up, z to the viewer (not negative)
  void setLight(const vec3f &towards);
  g3::Stats stats() const { return g3d_.getStats(); }
  size_t poolLeft() const { return pool_.left(); }

 private:
  enum class Grab : uint8_t { NONE, MODEL, LIGHT };
  // A button is a square tile, drawn whole: the model on a disc, its ring
  // and the squares around it, which are the screen's
  struct Button {
    int x, y;  // center
    g2::Texture tile;
    uint16_t *pixels;  // of the tile
  };

  void layout();
  bool makeTiles();
  // Draw tile i (models first, then shaders) anew, with the ring as selected
  void drawTile(int i);
  void setUpCamera(int w, int h, float halfHeight);
  void setUpMainCamera();
  // Draw a model alone into `o`, over its gray ground
  void drawPicture(const g2::Texture &o, uint16_t *pixels, ShaderId shader, float halfHeight);
  void buildScene();
  vec2f arrowOnScreen() const;
  void drawButton(g2::Graphics2D &g, const Button &b) const;
  void countFrame(float t);

  Pool pool_;
  void *arena_ = nullptr;
  int contexts_ = 1;
  g3::Graphics3D g3d_;
  Models models_;
  Shaders shaders_;
  Backdrop backdrop_;

  int width_ = 0, height_ = 0;
  int viewX_ = 0, viewW_ = 0;  // the columns of the 3D picture
  int viewY_ = 0, viewH_ = 0;  // and its rows
  float focal_ = 0;            // pixels
  int buttonR_ = 0, tileN_ = 0;  // the disc's radius, the tile's side
  uint32_t staleTiles_ = 0;      // a bit per tile to draw anew (models first)
  void *arena2d_ = nullptr;      // of the 2D context that draws the rings
  size_t arena2dBytes_ = 0;
  // The pose and the light of the pictures on the buttons, those at the start
  g3::mat4f tileTurn_ = g3::mat4f::identity();
  vec3f tileLight_ = {};
  Button modelButtons_[MODEL_COUNT] = {}, shaderButtons_[SHADER_COUNT] = {};

  ModelId model_ = ModelId::SPHERE;
  ShaderId shader_ = ShaderId::WATER;
  g3::mat4f turn_ = g3::mat4f::identity();
  vec3f light_ = {};  // towards it, in view space, unit length

  Grab grab_ = Grab::NONE;
  int lastX_ = 0, lastY_ = 0;
  vec2f grabOffset_ = {};  // from the pointer to the middle of the arrow
  float time_ = 0, releasedAt_ = -1e9f;
  float spin_ = 1;  // speed of the turning by itself, 0..1
  bool started_ = false, rendering_ = false;
  bool controlsChanged_ = true;
  bool rateChanged_ = false;
  int modelLeft_ = 0, modelTop_ = 0, modelRight_ = 0, modelBottom_ = 0;  // frameRect()'s square
  float countedFrom_ = 0;  // the frame rate: frames since then
  int frames_ = 0;
  char rate_[16] = "";  // as it is shown
};

}  // namespace shader3d

#endif
