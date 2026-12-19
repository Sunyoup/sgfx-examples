# Board glue for the Pimoroni PicoSystem: the clock, the panel (ST7789 on
# SPI, written by DMA), the buttons and the frame loop. After
# example/picosystem/demo3d/ of ShapoGFX 1.26.0. Added by ../CMakeLists.txt after
# pico_sdk_init() and after ShapoGFX (the target shapogfx):
#
#   add_subdirectory(board)
#   target_link_libraries(app PRIVATE board)
#   board_setup(app)
#
# Options (./build.sh -D...; do not pass them in CMAKE_CXX_FLAGS, which
# replaces the SDK's CPU flags):
#   -DBOARD_CODE_IN_RAM=       only the 3D span loops in RAM (frees RAM,
#                              slower scene build); default: all of gfx3d.cpp
#   -DBOARD_BACKLIGHT=100      backlight level, 0 to 100 (default 75)
#   -DBOARD_SYS_KHZ=...        system clock (default 250000)

# hardware_interp_headers turns the RP2 interpolator paths of the library on
target_link_libraries(shapogfx PRIVATE hardware_interp_headers)
# The SDK gives its code generation flags only to the executable's own
# sources: without them the unused functions of the library stay
target_compile_options(shapogfx PRIVATE
    -ffunction-sections -fdata-sections -fno-exceptions -fno-unwind-tables -fno-rtti)
target_compile_definitions(shapogfx PRIVATE
    # The span loops in RAM: the 16 KB XIP cache is shared by both cores
    "SHAPOGFX3D_HOT_ATTR=__attribute__((section(\".time_critical.gfx3d\")))"
    SHAPOGFX3D_HOT_INSTANTIATE=1
)

# An INTERFACE library, as the SDK's are: its sources and the SDK's are
# compiled once, by the program
set(BOARD_SOURCES ${CMAKE_CURRENT_LIST_DIR}/board.cpp)
set(BOARD_SOURCES ${BOARD_SOURCES} PARENT_SCOPE)
add_library(board INTERFACE)
target_sources(board INTERFACE ${BOARD_SOURCES})
target_include_directories(board INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(board INTERFACE
    shapoco::gfx
    pico_stdlib
    pico_multicore
    hardware_dma
    hardware_interp
    hardware_pwm
    hardware_spi
    hardware_vreg
)
target_compile_definitions(board INTERFACE
    # The stacks in SCRATCH_X / SCRATCH_Y, 4 KB each
    PICO_STACK_SIZE=4096
    PICO_CORE1_STACK_SIZE=4096
    # A larger RTT buffer, so that the lines of a log are not cut, and room
    # for a command line typed on the console (the default is 16 bytes)
    BUFFER_SIZE_UP=4096
    BUFFER_SIZE_DOWN=256
    # The SDK's float wrappers in RAM: what an application computes in float
    # (there is no FPU) does not go through the XIP cache
    PICO_FLOAT_IN_RAM=1
    # malloc() returns null when the heap is full instead of stopping the
    # program (board::alloc() reports it)
    PICO_MALLOC_PANIC=0
)
foreach(opt BOARD_BACKLIGHT BOARD_SYS_KHZ)
    if(DEFINED ${opt})
        target_compile_definitions(board INTERFACE ${opt}=${${opt}})
    endif()
endforeach()

# All of the 3D renderer's code in RAM: with only the span loops there, the
# scene build (the vertex stage and the primitive setup, on core0 alone) went
# through the XIP cache and took twice as long in the library's demo3d. The
# pattern is that of a linker script's EXCLUDE_FILE: the flash .text rule
# leaves the object out, so the catch-all *(.text*) of .data (copied to RAM at
# startup) takes it. Empty: the span loops alone.
set(BOARD_CODE_IN_RAM "*libshapogfx.a:gfx3d.cpp.o" CACHE STRING
    "Object files whose code runs from RAM")

# The settings of the executable
function(board_setup target)
    # Warnings for the project's own sources (not the SDK's, which the target
    # compiles as well)
    get_target_property(OWN_SOURCES ${target} SOURCES)
    set_property(SOURCE ${OWN_SOURCES} ${BOARD_SOURCES}
        TARGET_DIRECTORY ${target}
        APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra)
    # The log through the SWD probe (RTT); no USB stdio (its interrupts and
    # RAM)
    pico_enable_stdio_usb(${target} 0)
    pico_enable_stdio_uart(${target} 0)
    pico_enable_stdio_rtt(${target} 1)
    pico_add_extra_outputs(${target})
    if(BOARD_CODE_IN_RAM)
        set(INCL ${PICO_SDK_PATH}/src/rp2_common/pico_standard_link/script_include/default_text_excludes.incl)
        if(NOT EXISTS ${INCL})
            message(FATAL_ERROR "BOARD_CODE_IN_RAM needs Pico SDK 2.3 or later")
        endif()
        file(READ ${INCL} TEXT)
        string(REPLACE "*(EXCLUDE_FILE(" "*(EXCLUDE_FILE(${BOARD_CODE_IN_RAM} " TEXT "${TEXT}")
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/code_in_ram/default_text_excludes.incl "${TEXT}")
        pico_add_linker_script_override_path(${target} ${CMAKE_CURRENT_BINARY_DIR}/code_in_ram
            FILES default_text_excludes.incl)
    endif()
endfunction()
