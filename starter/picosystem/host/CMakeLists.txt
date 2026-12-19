# Preview on the PC: builds app/ against ShapoGFX and writes frames as PNG
# files, drawn in strips the way the board draws them. See ../preview.sh.
cmake_minimum_required(VERSION 3.16)
project(preview CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(NOT DEFINED ENV{SHAPOGFX_PATH})
  message(FATAL_ERROR
      "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

# The screen of the board (Pimoroni PicoSystem)
set(SCREEN_W 240)
set(SCREEN_H 240)

# The same options as ../CMakeLists.txt gives the board build
set(SHAPOGFX_FORMAT_GRAY1 0 CACHE STRING "" FORCE)
set(SHAPOGFX_FORMAT_RGB444 0 CACHE STRING "" FORCE)
set(SHAPOGFX3D_GOURAUD_STEP 4 CACHE STRING "" FORCE)
# (the board has no FPU: the 3D vertex stage and setup in fixed point, with
# smaller primitive records, so the preview shows the same pixels and the
# same arena use)
set(SHAPOGFX3D_FIXED_POINT 1 CACHE STRING "" FORCE)
set(SHAPOGFX3D_COMPACT_RECORDS 2 CACHE STRING "" FORCE)
set(SHAPOGFX2D_FIXED_POINT 1 CACHE STRING "" FORCE)
set(SHAPOGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SHAPOGFX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)

file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../app/*.cpp)
add_executable(preview main.cpp ${APP_SOURCES})
target_include_directories(preview PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../app)
target_compile_definitions(preview PRIVATE SCREEN_W=${SCREEN_W} SCREEN_H=${SCREEN_H})
target_compile_options(preview PRIVATE -Wall -Wextra)
target_link_libraries(preview PRIVATE shapoco::gfx)

# Smaller PNG files when zlib is installed (the preview works without it)
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
  target_link_libraries(preview PRIVATE ZLIB::ZLIB)
  target_compile_definitions(preview PRIVATE PREVIEW_ZLIB)
endif()
