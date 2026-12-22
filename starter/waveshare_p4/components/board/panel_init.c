// See panel_init.h. Board glue: an application does not need to change this
// file.

#include "panel_init.h"

#include <driver/i2c_master.h>
#include <esp_lcd_jd9365.h>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_touch_gt911.h>
#include <esp_ldo_regulator.h>
#include <stdio.h>

#define I2C_PORT 1
#define I2C_SDA 7
#define I2C_SCL 8
#define I2C_HZ 400000
// On the panel: a controller of the backlight, register 0x96 = 0..255
#define BACKLIGHT_ADDR 0x45
#define BACKLIGHT_REG 0x96
// LDO_VO3 feeds VDD_MIPI_DPHY
#define DSI_PHY_LDO_CHAN 3
#define DSI_PHY_LDO_MV 2500
#define DSI_LANES 2
#define DSI_LANE_MBPS 1500
#define PANEL_W 800
#define PANEL_H 1280

static i2c_master_bus_handle_t s_i2c;
static i2c_master_dev_handle_t s_backlight;
static esp_lcd_touch_handle_t s_touch;

#define TRY(x, what)                                                   \
  do {                                                                 \
    const esp_err_t err_ = (x);                                        \
    if (err_ != ESP_OK) {                                              \
      printf("board: %s failed: %s\n", what, esp_err_to_name(err_)); \
      return err_;                                                     \
    }                                                                  \
  } while (0)

esp_err_t board_backlight_set(uint8_t level) {
  if (!s_backlight) return ESP_ERR_INVALID_STATE;
  const uint8_t data[2] = {BACKLIGHT_REG, level};
  return i2c_master_transmit(s_backlight, data, sizeof(data), 100);
}

esp_err_t board_panel_init(board_panel_t *out) {
  const i2c_master_bus_config_t bus = {
      .i2c_port = I2C_PORT,
      .sda_io_num = I2C_SDA,
      .scl_io_num = I2C_SCL,
      .clk_source = I2C_CLK_SRC_DEFAULT,
      .glitch_ignore_cnt = 7,
      .flags.enable_internal_pullup = true,
  };
  TRY(i2c_new_master_bus(&bus, &s_i2c), "I2C bus");
  const i2c_device_config_t bl = {
      .dev_addr_length = I2C_ADDR_BIT_LEN_7,
      .device_address = BACKLIGHT_ADDR,
      .scl_speed_hz = I2C_HZ,
  };
  TRY(i2c_master_bus_add_device(s_i2c, &bl, &s_backlight), "backlight device");
  // Dark while the panel comes up; a panel without this controller still
  // gives a picture
  if (board_backlight_set(0) != ESP_OK) printf("board: no backlight controller at 0x%02x\n", BACKLIGHT_ADDR);

  esp_ldo_channel_handle_t ldo = NULL;
  const esp_ldo_channel_config_t ldo_cfg = {
      .chan_id = DSI_PHY_LDO_CHAN,
      .voltage_mv = DSI_PHY_LDO_MV,
  };
  TRY(esp_ldo_acquire_channel(&ldo_cfg, &ldo), "DSI PHY LDO");

  esp_lcd_dsi_bus_handle_t dsi = NULL;
  const esp_lcd_dsi_bus_config_t dsi_cfg = {
      .bus_id = 0,
      .num_data_lanes = DSI_LANES,
      .lane_bit_rate_mbps = DSI_LANE_MBPS,
  };
  TRY(esp_lcd_new_dsi_bus(&dsi_cfg, &dsi), "DSI bus");

  esp_lcd_panel_io_handle_t io = NULL;
  const esp_lcd_dbi_io_config_t dbi = {
      .virtual_channel = 0,
      .lcd_cmd_bits = 8,
      .lcd_param_bits = 8,
  };
  TRY(esp_lcd_new_panel_io_dbi(dsi, &dbi, &io), "DBI IO");

  // One framebuffer, which the PPA writes into while it is scanned out
  esp_lcd_dpi_panel_config_t dpi = JD9365_800_1280_PANEL_60HZ_DPI_CONFIG(LCD_COLOR_PIXEL_FORMAT_RGB565);
  dpi.num_fbs = 1;
  jd9365_vendor_config_t vendor = {
      .mipi_config =
          {
              .dsi_bus = dsi,
              .dpi_config = &dpi,
              .lane_num = DSI_LANES,
          },
  };
  const esp_lcd_panel_dev_config_t dev = {
      .reset_gpio_num = -1,
      .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
      .bits_per_pixel = 16,
      .vendor_config = &vendor,
  };
  esp_lcd_panel_handle_t panel = NULL;
  TRY(esp_lcd_new_panel_jd9365(io, &dev, &panel), "JD9365 panel");
  TRY(esp_lcd_panel_reset(panel), "panel reset");
  TRY(esp_lcd_panel_init(panel), "panel init");
  TRY(esp_lcd_panel_disp_on_off(panel, true), "panel on");

  void *fb = NULL;
  TRY(esp_lcd_dpi_panel_get_frame_buffer(panel, 1, &fb), "framebuffer");
  out->fb = (uint16_t *)fb;
  out->width = PANEL_W;
  out->height = PANEL_H;
  return ESP_OK;
}

esp_err_t board_touch_init(void) {
  static const uint8_t addrs[] = {ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS,
                                  ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS_BACKUP};
  esp_err_t err = ESP_FAIL;
  for (size_t i = 0; i < sizeof(addrs); i++) {
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_cfg.dev_addr = addrs[i];
    io_cfg.scl_speed_hz = I2C_HZ;
    esp_lcd_panel_io_handle_t io = NULL;
    err = esp_lcd_new_panel_io_i2c(s_i2c, &io_cfg, &io);
    if (err != ESP_OK) continue;
    esp_lcd_touch_io_gt911_config_t gt911 = {.dev_addr = addrs[i]};
    const esp_lcd_touch_config_t cfg = {
        .x_max = PANEL_W,
        .y_max = PANEL_H,
        .rst_gpio_num = -1,
        .int_gpio_num = -1,
        .driver_data = &gt911,
    };
    err = esp_lcd_touch_new_i2c_gt911(io, &cfg, &s_touch);
    if (err == ESP_OK) {
      printf("board: GT911 at 0x%02x\n", addrs[i]);
      return ESP_OK;
    }
    esp_lcd_panel_io_del(io);
  }
  printf("board: no GT911 touch: %s\n", esp_err_to_name(err));
  return err;
}

bool board_touch_read(int *x, int *y) {
  if (!s_touch || esp_lcd_touch_read_data(s_touch) != ESP_OK) return false;
  esp_lcd_touch_point_data_t p[1];
  uint8_t n = 0;
  if (esp_lcd_touch_get_data(s_touch, p, &n, 1) != ESP_OK || n == 0) return false;
  *x = p[0].x;
  *y = p[0].y;
  return true;
}
