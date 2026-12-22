#ifndef BOARD_PANEL_OUT_HPP
#define BOARD_PANEL_OUT_HPP

// Where the strips go: one queue per drawing core, each with two buffers of
// RGB565_SWAPPED rows, one being drawn while the other is pushed, so the
// cores never wait for each other's pushes. panel_ppa.cpp (ESP32-P4: PPA
// into the MIPI-DSI framebuffer) implements it. Board glue: an application
// does not need to change this file.

#include <cstdint>

namespace board {

class PanelOut {
 public:
  virtual ~PanelOut() = default;

  static constexpr int QUEUES_MAX = 2;

  // The panel's framebuffer: a portrait raster of panelW x panelH RGB565
  // little-endian pixels, scanned out continuously. Allocate `queues` (1 or
  // 2) pairs of buffers for landscape frames of w x h pixels (panelH / scale
  // by panelW / scale) pushed stripH rows at a time. ccw: the frame is turned
  // a quarter counter-clockwise onto the panel (its top along the panel's
  // left edge), else clockwise. Call once; false if anything failed.
  virtual bool init(uint16_t *fb, int panelW, int panelH, bool ccw, int w, int h, int scale,
                    int stripH, int queues) = 0;

  // Push rows [y, y + rows) of the frame from buffer i of queue q. Returns
  // at once; the buffer must not be drawn into until drain(q) has returned.
  // A queue is used from one task at a time.
  virtual void submit(int q, int i, int y, int rows) = 0;

  // Wait for the push in flight on queue q, if any. Idempotent.
  virtual void drain(int q) = 0;

  uint16_t *buffer(int q, int i) const { return buf_[q][i]; }

 protected:
  uint16_t *buf_[QUEUES_MAX][2] = {};
};

// The implementation for this target
PanelOut &panelOut();

}  // namespace board

#endif
