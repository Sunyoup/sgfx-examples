// Strips -> PPA -> the MIPI-DSI framebuffer of the Waveshare 800x1280 panel.
// Board glue: an application does not need to change this file.
//
// The frame is a landscape picture of (panel height / scale) x (panel width /
// scale) pixels, in strips of RGB565 big-endian (RGB565_SWAPPED); the panel
// is an 800x1280 portrait raster, RGB565 little-endian, scanned out
// continuously from PSRAM by the DPI. The PPA scales each strip, turns it a
// quarter and swaps the bytes on its way into the framebuffer:
//
//   counter-clockwise (PPA_SRM_ROTATION_ANGLE_90; the PPA's angles run
//   counter-clockwise) maps landscape (u, v) to panel (X, Y) = (v, H-1 - u):
//   the strip lands at X = v0. Clockwise (ANGLE_270) maps it to
//   (W-1 - v, u): the strip lands at X = W - v0 - rows.
//
// After starter/m5tab5's panel_ppa.cpp (a queue per drawing core), with the
// framebuffer from esp_lcd's DPI panel instead of M5GFX.

#include <driver/ppa.h>
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cstdio>
#include <cstring>

#include "panel_out.hpp"

namespace board {

namespace {

// The PPA reads the strip as a bus master, which does not see the CPU's data
// cache, so what was just drawn has to be written back first
void flushForDma(const void *p, size_t bytes) {
  static bool complained = false;
  const esp_err_t err = esp_cache_msync(
      (void *)p, bytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_TYPE_DATA);
  if (err != ESP_OK && !complained) {
    complained = true;
    std::printf("cache msync refused the strip buffer, err %d\n", (int)err);
  }
}

bool IRAM_ATTR onPpaDone(ppa_client_handle_t, ppa_event_data_t *, void *user) {
  auto sem = (SemaphoreHandle_t)user;
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(sem, &woken);
  return woken == pdTRUE;
}

class PpaPanelOut : public PanelOut {
 public:
  bool init(uint16_t *fb, int panelW, int panelH, bool ccw, int w, int h, int scale, int stripH,
            int queues) override {
    if (queues < 1 || queues > QUEUES_MAX || !fb) return false;
    if (w * scale != panelH || h * scale != panelW) {
      std::printf("unexpected geometry: panel %dx%d, frame %dx%d x%d\n", panelW, panelH, w, h,
                  scale);
      return false;
    }
    queues_ = queues;
    panelFb_ = fb;
    panelW_ = panelW;
    panelH_ = panelH;
    ccw_ = ccw;
    panelBytes_ = (uint32_t)panelW_ * panelH_ * 2;
    w_ = w;
    scale_ = scale;
    // Black, and through the cache to PSRAM now, not later over what the
    // PPA puts there
    memset(panelFb_, 0, panelBytes_);
    esp_cache_msync(panelFb_, panelBytes_,
                    ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_TYPE_DATA);

    // A PPA client per queue, each with its own completion semaphore: the
    // PPA serializes the transfers of all clients on the one SRM engine
    const size_t bytes = (size_t)w * stripH * 2;
    for (int q = 0; q < queues_; q++) {
      Queue &qu = q_[q];
      ppa_client_config_t cfg = {};
      cfg.oper_type = PPA_OPERATION_SRM;
      cfg.max_pending_trans_num = 2;
      ppa_client_handle_t ppa = nullptr;
      if (ppa_register_client(&cfg, &ppa) != ESP_OK) {
        std::printf("ppa_register_client failed\n");
        return false;
      }
      qu.ppa = ppa;
      qu.done = xSemaphoreCreateBinary();
      if (!qu.done) return false;
      ppa_event_callbacks_t cbs = {};
      cbs.on_trans_done = onPpaDone;
      if (ppa_client_register_event_callbacks(ppa, &cbs) != ESP_OK) {
        std::printf("ppa callbacks failed\n");
        return false;
      }
      // Internal SRAM, so that the PPA's reads do not share the PSRAM bus
      // with its writes and the DSI's scan-out; aligned to the L2 cache line
      // for the msync. If the internal RAM is too broken up (a network
      // started early can do that), PSRAM: slower, but a picture.
      for (int i = 0; i < 2; i++) {
        buf_[q][i] = (uint16_t *)heap_caps_aligned_alloc(CONFIG_CACHE_L2_CACHE_LINE_SIZE, bytes,
                                                         MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (!buf_[q][i]) {
          std::printf("board: strip buffer (%u bytes) in PSRAM, internal RAM largest block %u\n",
                      (unsigned)bytes,
                      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL |
                                                                 MALLOC_CAP_8BIT));
          buf_[q][i] = (uint16_t *)heap_caps_aligned_alloc(CONFIG_CACHE_L2_CACHE_LINE_SIZE, bytes,
                                                           MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        }
        if (!buf_[q][i]) {
          std::printf("strip buffer (%u bytes) did not fit\n", (unsigned)bytes);
          return false;
        }
        memset(buf_[q][i], 0, bytes);
      }
    }
    return true;
  }

  void submit(int q, int i, int y, int rows) override {
    Queue &qu = q_[q];
    const uint32_t v0 = (uint32_t)y * scale_;
    const uint32_t strip = (uint32_t)rows * scale_;

    ppa_srm_oper_config_t op = {};
    op.in.buffer = buf_[q][i];
    op.in.pic_w = w_;
    op.in.pic_h = rows;
    op.in.block_w = w_;
    op.in.block_h = rows;
    op.in.srm_cm = PPA_SRM_COLOR_MODE_RGB565;

    op.out.buffer = panelFb_;
    op.out.buffer_size = panelBytes_;
    op.out.pic_w = panelW_;
    op.out.pic_h = panelH_;
    op.out.block_offset_x = ccw_ ? v0 : (panelW_ - v0 - strip);
    op.out.block_offset_y = 0;
    op.out.srm_cm = PPA_SRM_COLOR_MODE_RGB565;

    op.rotation_angle = ccw_ ? PPA_SRM_ROTATION_ANGLE_90 : PPA_SRM_ROTATION_ANGLE_270;
    op.scale_x = (float)scale_;
    op.scale_y = (float)scale_;
    // RGB565 big-endian in, little-endian in the DSI framebuffer
    op.byte_swap = true;
    op.mode = PPA_TRANS_MODE_NON_BLOCKING;
    op.user_data = qu.done;

    flushForDma(buf_[q][i], (size_t)w_ * rows * 2);
    const esp_err_t err = ppa_do_scale_rotate_mirror((ppa_client_handle_t)qu.ppa, &op);
    if (err != ESP_OK) {
      static bool complained = false;
      if (!complained) {
        complained = true;
        std::printf("ppa refused the strip, err %d, x %u\n", (int)err,
                    (unsigned)op.out.block_offset_x);
      }
      return;
    }
    qu.pending = true;
  }

  void drain(int q) override {
    Queue &qu = q_[q];
    if (!qu.pending) return;
    xSemaphoreTake((SemaphoreHandle_t)qu.done, portMAX_DELAY);
    qu.pending = false;
  }

 private:
  struct Queue {
    void *ppa = nullptr;
    void *done = nullptr;
    bool pending = false;
  };
  Queue q_[QUEUES_MAX];
  int queues_ = 1;
  uint16_t *panelFb_ = nullptr;
  uint32_t panelBytes_ = 0;
  int panelW_ = 0, panelH_ = 0;
  bool ccw_ = true;
  int w_ = 0, scale_ = 1;
};

}  // namespace

PanelOut &panelOut() {
  static PpaPanelOut out;
  return out;
}

}  // namespace board
