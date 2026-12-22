#ifndef BOARD_PANEL_INIT_H
#define BOARD_PANEL_INIT_H

// Bring-up of the Waveshare 8-DSI-TOUCH-A panel on the ESP32-P4-NANO /
// ESP32-P4-WIFI6-DB: the JD9365 over MIPI-DSI (2 lanes), its backlight
// (a controller at I2C 0x45 on the panel) and the GT911 touch, both on the
// board's I2C bus (SDA GPIO7, SCL GPIO8). Values as in Waveshare's BSP for
// these boards. In C: the drivers' configuration macros are C initializers.
// Board glue: an application does not need to change this file.

#include <stdbool.h>
#include <stdint.h>

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

// The panel's raster: portrait, RGB565 little-endian, scanned out from
// PSRAM continuously once this has returned
typedef struct {
  uint16_t *fb;
  int width;   // 800
  int height;  // 1280
} board_panel_t;

// The I2C bus, the DSI PHY's power, the panel and its one framebuffer. The
// backlight stays off (board_backlight_set() turns it on).
esp_err_t board_panel_init(board_panel_t *out);

// 0..255
esp_err_t board_backlight_set(uint8_t level);

// The GT911 at either of its addresses; after board_panel_init()
esp_err_t board_touch_init(void);

// The first touch point in panel pixels (portrait); false when nothing is
// touched or the touch is not up
bool board_touch_read(int *x, int *y);

#ifdef __cplusplus
}
#endif

#endif
