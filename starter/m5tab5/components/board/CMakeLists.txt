# Board glue for the M5Stack Tab5: M5Unified bring-up, touch, the frame
# loop and the panel output (PPA, scaled into the MIPI-DSI framebuffer).
idf_component_register(
    SRCS "board.cpp" "panel_ppa.cpp"
    INCLUDE_DIRS "."
    REQUIRES shapo-gfx
    PRIV_REQUIRES m5unified m5gfx esp_timer esp_driver_usb_serial_jtag esp_driver_ppa esp_mm
)
# -Wno-literal-suffix: a header of ESP-IDF 5.5 (esp_private/periph_ctrl.h)
# that M5GFX 0.2.25 includes trips it in every C++ file
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Wno-literal-suffix)
