# Preview of a demo on the PC: included by demo/NAME/host/CMakeLists.txt
# after project(), with SCREEN_W and SCREEN_H set and the library options
# (set(SHAPOGFX3D_SHADER 1 CACHE STRING "" FORCE)) chosen. Builds
# ../app/*.cpp with host/config.hpp into `preview` (see ../preview.sh).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(NOT DEFINED ENV{SHAPOGFX_PATH})
  message(FATAL_ERROR
      "SHAPOGFX_PATH is not set: clone https://github.com/shapoco/shapo-gfx and point SHAPOGFX_PATH at it")
endif()

set(SHAPOGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SHAPOGFX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory($ENV{SHAPOGFX_PATH} shapo-gfx)

file(GLOB APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../app/*.cpp)
add_executable(preview main.cpp ${APP_SOURCES})
# config.hpp of this directory, then the application
target_include_directories(preview PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../app)
target_compile_definitions(preview PRIVATE SCREEN_W=${SCREEN_W} SCREEN_H=${SCREEN_H} ${DEMO_DEFINITIONS})
target_compile_options(preview PRIVATE -Wall -Wextra)
target_link_libraries(preview PRIVATE shapoco::gfx)

# Smaller PNG files when zlib is installed (the preview works without it)
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
  target_link_libraries(preview PRIVATE ZLIB::ZLIB)
  target_compile_definitions(preview PRIVATE PREVIEW_ZLIB)
endif()
