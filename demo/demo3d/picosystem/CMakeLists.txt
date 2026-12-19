# demo3d on the Pimoroni PicoSystem (RP2040, 240x240, buttons): the scenes
# streamed to the panel in short strips by both cores, in the library's
# fixed-point build. Any button goes on to the next scene.
# The application is ../app/, the board glue and main.cpp are those of the
# starter (../../../starter/picosystem/), used in place; config.hpp of this
# directory holds the application's choices for this board.
#
#   ./build.sh          # build/demo3d.uf2 (and demo3d.elf)
#   ./run.sh            # build and flash (debug probe, OpenOCD)
#   ./monitor.sh [SECS] # log (RTT through the probe)
#
# Options (./build.sh -D...):
#   -DBOARD_CODE_IN_RAM=     only the 3D span loops in RAM
#   -DBOARD_BACKLIGHT=100    backlight level, 0 to 100 (default 75)

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{SHAPOGFX_PATH})
    message(FATAL_ERROR
        "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

set(STARTER ${CMAKE_CURRENT_LIST_DIR}/../../../starter/picosystem)
# The board and the Pico SDK ($PICO_SDK_PATH, default ~/pico/pico-sdk)
include(${STARTER}/board/pico_import.cmake)

project(demo3d C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# No FPU: the vertex stage and the primitive setup in integers, and with
# them the scenes' shaders, which compute in `scalar`. Smaller primitive
# records, so that the arena holds more
set(SHAPOGFX3D_FIXED_POINT 1 CACHE STRING "" FORCE)
set(SHAPOGFX3D_COMPACT_RECORDS 2 CACHE STRING "" FORCE)
# The scenes paint with custom shaders
set(SHAPOGFX3D_SHADER 1 CACHE STRING "" FORCE)
# Only RGB565_SWAPPED is drawn into: each target format of the renderer
# costs RAM code (30 KB for RGB444)
set(SHAPOGFX_FORMAT_RGB565 0 CACHE STRING "" FORCE)
set(SHAPOGFX_FORMAT_RGB444 0 CACHE STRING "" FORCE)
set(SHAPOGFX_FORMAT_GRAY1 0 CACHE STRING "" FORCE)
add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)
# (the renderer's code in RAM, the span loops' sections and the compile
# options of the library are the board's: board/CMakeLists.txt)
add_subdirectory(${STARTER}/board board)

file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../app/*.cpp)
add_executable(demo3d ${STARTER}/main/main.cpp ${APP_SOURCES})
# config.hpp of this directory, then the application
target_include_directories(demo3d PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/../app)
target_link_libraries(demo3d PRIVATE board)
board_setup(demo3d)
