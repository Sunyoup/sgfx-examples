# demo3d on the Waveshare RP2350-Touch-LCD-2 (320x240 landscape, two cores,
# touch).
# The application is ../app/, the board glue and main.cpp are those of the
# starter (../../../starter/rp2350-touch-lcd-2/), used in place; config.hpp of
# this directory holds the application's choices for this board.
#
#   ./build.sh          # build/demo3d.uf2 (and demo3d.elf)
#   ./run.sh            # build and flash (picotool)
#   ./monitor.sh [PORT] # log over USB
#
# Options (./build.sh -D...):
#   -DDEMO3D_CODE_IN_RAM=OFF    the scenes' code (their shaders) in flash
#   -DDEMO3D_MODELS_IN_RAM=OFF  the scenes' meshes and textures in flash
#   -DBOARD_CODE_IN_RAM=OFF     the renderer's code in flash too

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{SHAPOGFX_PATH})
    message(FATAL_ERROR
        "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

set(STARTER ${CMAKE_CURRENT_LIST_DIR}/../../../starter/rp2350-touch-lcd-2)
# The board and the Pico SDK ($PICO_SDK_PATH, default ~/pico/pico-sdk)
include(${STARTER}/board/pico_import.cmake)

project(demo3d C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# The code of the renderer (the board's BOARD_CODE_IN_RAM) and of the scenes
# with their shaders in RAM: through the 16 KB XIP cache they would push
# each other out.
option(DEMO3D_CODE_IN_RAM "Run the scenes' code from RAM" ON)
# The scenes' models (meshes and textures, constant data made for flash) in
# RAM too, about 100 KB: the shaders read the textures for every pixel, and
# through the XIP cache the lace alone cost a quarter of the frame. Not the
# arowana tank's (124 KB): it does not fit beside the strips, and it runs at
# 32 to 36 fps from flash
option(DEMO3D_MODELS_IN_RAM "Keep the scenes' meshes and textures in RAM" ON)

# The custom shaders of gfx3d (off by default)
set(SHAPOGFX3D_SHADER 1 CACHE STRING "" FORCE)
add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)
add_subdirectory(${STARTER}/board board)

file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../app/*.cpp)
add_executable(demo3d ${STARTER}/main/main.cpp ${APP_SOURCES})
# config.hpp of this directory, then the application
target_include_directories(demo3d PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/../app)
target_link_libraries(demo3d PRIVATE board)
if(DEMO3D_CODE_IN_RAM)
    set(BOARD_CODE_IN_RAM_FILES
        *app/plant_by_the_window.cpp.o *app/snowy_mountain.cpp.o
        *app/nightmare_city.cpp.o *app/arowana_tank.cpp.o)
endif()
if(DEMO3D_MODELS_IN_RAM)
    set(BOARD_RODATA_IN_RAM_FILES
        *app/plant_by_the_window.cpp.o *app/snowy_mountain.cpp.o
        *app/nightmare_city.cpp.o)
endif()
board_setup(demo3d)
