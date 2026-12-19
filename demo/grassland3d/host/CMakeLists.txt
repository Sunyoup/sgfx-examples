# grassland3d on the PC: frames as PNG files (../preview.sh)
#   -DGRASSLAND3D_TWO_SCENES=1   the two-scene form of the demo (a board
#                                building a frame while the previous one is
#                                drawn), for checking that the picture is the same
cmake_minimum_required(VERSION 3.16)
project(preview CXX)
set(SCREEN_W 480)
set(SCREEN_H 320)
set(SHAPOGFX3D_SHADER 1 CACHE STRING "" FORCE)
if(GRASSLAND3D_TWO_SCENES)
  set(DEMO_DEFINITIONS GRASSLAND3D_TWO_SCENES=1)
endif()
include(../../host.cmake)
