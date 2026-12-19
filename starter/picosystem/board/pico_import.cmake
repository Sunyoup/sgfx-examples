# Included by ../CMakeLists.txt before project(): selects the board and
# imports the Pico SDK. Board glue.
#
# The SDK is taken from $PICO_SDK_PATH, or ~/pico/pico-sdk when it is not
# set. picotool (which makes the .uf2) is the installed one the SDK finds
# (or $picotool_DIR); without one the SDK downloads and builds it.

set(PICO_BOARD pimoroni_picosystem)
set(PICO_PLATFORM rp2040)
if(NOT PICO_SDK_PATH)
    if(DEFINED ENV{PICO_SDK_PATH})
        set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
    else()
        set(PICO_SDK_PATH $ENV{HOME}/pico/pico-sdk)
    endif()
endif()
set(PICO_SDK_PATH ${PICO_SDK_PATH} CACHE PATH "Path to the Pico SDK")
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)
