# The application (../../app/, every .cpp file there) with the main.cpp of
# starter/m5cores3, which connects it to the board component of that starter.
# config.hpp is the one of this project (..), not the starter's.
set(STARTER "${CMAKE_CURRENT_LIST_DIR}/../../../../starter/m5cores3")
file(GLOB APP_SRCS "${CMAKE_CURRENT_LIST_DIR}/../../app/*.cpp")

idf_component_register(
    SRCS "${STARTER}/main/main.cpp" ${APP_SRCS}
    INCLUDE_DIRS ".." "../../app"
    PRIV_REQUIRES board shapo-gfx
)

# Without these, fmax() and fmin() are library calls on the Xtensa cores, as
# they have to return the number where one argument is a NaN. The scene makes
# no NaNs. Divisions are calls as well, so those by constants are to become
# multiplications.
target_compile_options(${COMPONENT_LIB} PRIVATE
    -fno-math-errno -ffinite-math-only -fno-signed-zeros -freciprocal-math)

# The ESP32-S3 draws 320x240 pixels: a coarser terrain for it. Its code comes
# from flash through a cache of 32 KB that the two cores share, so the shader
# of the grass and the scanline loop of the renderer go to internal RAM.
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    GRASSLAND3D_TERRAIN_CELLS=8
    "GRASSLAND3D_HOT_ATTR=__attribute__((section(\".iram1.grassland3d\")))")
idf_component_get_property(SHAPOGFX_LIB shapo-gfx COMPONENT_LIB)
target_compile_definitions(${SHAPOGFX_LIB} PRIVATE
    "SHAPOGFX3D_HOT_ATTR=__attribute__((section(\".iram1.gfx3d\")))")
