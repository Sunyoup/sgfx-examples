# Board glue for the Waveshare ESP32-P4-NANO / ESP32-P4-WIFI6-DB with an
# 800x1280 MIPI-DSI panel (JD9365, GT911 touch): panel and touch bring-up,
# the frame loop and the panel output (PPA, scaled into the DPI framebuffer).
idf_component_register(
    SRCS "board.cpp" "panel_ppa.cpp" "panel_init.c"
    INCLUDE_DIRS "."
    REQUIRES shapo-gfx
    PRIV_REQUIRES esp_lcd esp_timer esp_driver_i2c esp_driver_uart esp_driver_ppa esp_mm
                  esp_hw_support
)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
