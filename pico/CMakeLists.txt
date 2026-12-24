cmake_minimum_required(VERSION 3.13)

# Must be set before the SDK is imported
set(PICO_BOARD pico2_w CACHE STRING "Board type: pico, pico_w, pico2 or pico2_w")

include(pico_sdk_import.cmake)
if (PICO_SDK_VERSION_STRING VERSION_LESS "2.1.0")
    message(FATAL_ERROR "This needs Pico SDK 2.1.0 or later, but ${PICO_SDK_PATH} is ${PICO_SDK_VERSION_STRING}. Pass -DPICO_SDK_PATH=/path/to/newer/sdk")
endif()

project(wiggler C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(WIGGLE_MIN_INTERVAL 30 CACHE STRING "Min seconds between wiggles")
set(WIGGLE_MAX_INTERVAL 90 CACHE STRING "Max seconds between wiggles")
set(WIGGLE_DISTANCE 4 CACHE STRING "Pixels moved out and back")

add_executable(wiggler main.c usb_descriptors.c)
target_include_directories(wiggler PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(wiggler PRIVATE
    WIGGLE_MIN_INTERVAL=${WIGGLE_MIN_INTERVAL}
    WIGGLE_MAX_INTERVAL=${WIGGLE_MAX_INTERVAL}
    WIGGLE_DISTANCE=${WIGGLE_DISTANCE}
)
set_source_files_properties(main.c usb_descriptors.c PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra")

target_link_libraries(wiggler PRIVATE
    pico_stdlib
    pico_rand
    pico_unique_id
    tinyusb_device
)

# Wi-Fi boards: wireless chip support without networking, needed for the LED
if (PICO_CYW43_SUPPORTED)
    target_link_libraries(wiggler PRIVATE pico_cyw43_arch_none)
endif()

# The USB port is only a mouse: no serial console
pico_enable_stdio_usb(wiggler 0)
pico_enable_stdio_uart(wiggler 0)

pico_add_extra_outputs(wiggler)
