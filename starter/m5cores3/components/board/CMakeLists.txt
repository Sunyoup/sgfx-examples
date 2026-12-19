# Board glue for the M5Stack CoreS3: M5Unified bring-up, touch, the frame
# loop and the panel output (SPI DMA).
idf_component_register(
    SRCS "board.cpp" "panel_spi.cpp"
    INCLUDE_DIRS "."
    REQUIRES shapo-gfx
    PRIV_REQUIRES m5unified m5gfx esp_timer
)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
