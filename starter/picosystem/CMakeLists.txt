# ShapoGFX starter for the Pimoroni PicoSystem (RP2040, 240x240 ST7789 on
# SPI, buttons). Pico SDK 2.3 or later. See README.md.
#
#   ./preview.sh        # the picture as a PNG file, on the PC
#   ./build.sh          # build/app.uf2 (and app.elf)
#   ./run.sh            # build and flash (debug probe, OpenOCD)
#   ./monitor.sh [SECS] # log (RTT through the probe)
#
# ShapoGFX is the clone that SHAPOGFX_PATH points at, added as a
# subdirectory.

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{SHAPOGFX_PATH})
    message(FATAL_ERROR
        "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

# The board and the Pico SDK ($PICO_SDK_PATH, default ~/pico/pico-sdk)
include(${CMAKE_CURRENT_LIST_DIR}/board/pico_import.cmake)

project(app C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# The options of ShapoGFX: keep them in step with host/CMakeLists.txt, which
# gives the preview the same ones. As cache variables before
# add_subdirectory(), not as -D in CMAKE_CXX_FLAGS (that replaces the SDK's
# CPU flags).
set(SHAPOGFX_FORMAT_GRAY1 0 CACHE STRING "" FORCE)
set(SHAPOGFX_FORMAT_RGB444 0 CACHE STRING "" FORCE)
# Textured Gouraud spans update their color every 4 pixels: the library's
# default on the RP2040 / RP2350, written out so that the preview can match
set(SHAPOGFX3D_GOURAUD_STEP 4 CACHE STRING "" FORCE)
# No FPU: the 3D vertex stage and the primitive setup in integers. Smaller
# primitive records, so that the same arena holds more triangles
set(SHAPOGFX3D_FIXED_POINT 1 CACHE STRING "" FORCE)
set(SHAPOGFX3D_COMPACT_RECORDS 2 CACHE STRING "" FORCE)
# The setup of transformed images and rigs in integers too: the library's
# default without an FPU, written out so that the preview can match
set(SHAPOGFX2D_FIXED_POINT 1 CACHE STRING "" FORCE)
add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)

add_subdirectory(board)

# main/main.cpp connects the application (app/, every .cpp file there) to the
# board. A new source file is picked up when cmake configures again, which
# build.sh and run.sh always do. Add the SDK libraries the application's
# services need (hardware_adc, hardware_rtc, ...) to target_link_libraries.
file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/app/*.cpp)
add_executable(app main/main.cpp ${APP_SOURCES})
target_include_directories(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/app)
target_link_libraries(app PRIVATE board)
board_setup(app)
