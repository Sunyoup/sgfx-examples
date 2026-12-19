# demo2d on the Waveshare RP2350-Touch-LCD-2 (320x240 landscape, two cores).
# The application is ../app/, the board glue and main.cpp are those of the
# starter (../../../starter/rp2350-touch-lcd-2/), used in place; config.hpp of
# this directory holds the application's choices for this board.
#
#   ./build.sh          # build/demo2d.uf2 (and demo2d.elf)
#   ./run.sh            # build and flash (picotool)
#   ./monitor.sh [PORT] # log over USB

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{SHAPOGFX_PATH})
    message(FATAL_ERROR
        "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

set(STARTER ${CMAKE_CURRENT_LIST_DIR}/../../../starter/rp2350-touch-lcd-2)
# The board and the Pico SDK ($PICO_SDK_PATH, default ~/pico/pico-sdk)
include(${STARTER}/board/pico_import.cmake)

project(demo2d C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# Nothing of the 3D renderer is drawn: no code is placed in RAM
set(BOARD_CODE_IN_RAM OFF CACHE BOOL "" FORCE)

add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)
add_subdirectory(${STARTER}/board board)

file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../app/*.cpp)
add_executable(demo2d ${STARTER}/main/main.cpp ${APP_SOURCES})
# config.hpp of this directory, then the application
target_include_directories(demo2d PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/../app)
target_link_libraries(demo2d PRIVATE board)
board_setup(demo2d)
