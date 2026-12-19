# demorig on the Waveshare RP2350-Touch-LCD-2 (320x240 landscape, two cores,
# touch).
# The application is ../app/, the board glue and main.cpp are those of the
# starter (../../../starter/rp2350-touch-lcd-2/), used in place; config.hpp of
# this directory holds the application's choices for this board.
#
#   ./build.sh          # build/demorig.uf2 (and demorig.elf)
#   ./run.sh            # build and flash (picotool)
#   ./monitor.sh [PORT] # log over USB
#
# Options (./build.sh -D...):
#   -DDEMORIG_ATLAS=OFF   one texture per image instead of the atlas

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{SHAPOGFX_PATH})
    message(FATAL_ERROR
        "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

set(STARTER ${CMAKE_CURRENT_LIST_DIR}/../../../starter/rp2350-touch-lcd-2)
# The board and the Pico SDK ($PICO_SDK_PATH, default ~/pico/pico-sdk)
include(${STARTER}/board/pico_import.cmake)

project(demorig C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# The character: the atlas (default: a power-of-two stride, so the turned
# parts take the SIO interpolator path; 28.6 fps against 28.0 at zoom 1,
# 2026-10-03) or one texture per image (-DDEMORIG_ATLAS=OFF, as on the
# M5Stack: fewer bytes read from flash per frame)
option(DEMORIG_ATLAS "Use the atlas model (rgb_chan.hpp)" ON)
# Nothing of the 3D renderer is drawn: no code is placed in RAM
set(BOARD_CODE_IN_RAM OFF CACHE BOOL "" FORCE)

add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)
add_subdirectory(${STARTER}/board board)

file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../app/*.cpp)
add_executable(demorig ${STARTER}/main/main.cpp ${APP_SOURCES})
# config.hpp of this directory, then the application
target_include_directories(demorig PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/../app)
target_link_libraries(demorig PRIVATE board)
if(NOT DEMORIG_ATLAS)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../app/scene.cpp PROPERTIES
        COMPILE_DEFINITIONS "DEMORIG_MODEL_HEADER=\"model/rgb_chan_sep.hpp\"")
endif()
board_setup(demorig)
