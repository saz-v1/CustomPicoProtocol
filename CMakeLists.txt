cmake_minimum_required(VERSION 3.13)

# Include the Pico SDK (ensure pico_sdk_import.cmake is in your project root)
include(pico_sdk_import.cmake)

# Project name matches the directory "CAP Worksheet 2"
project(cap_worksheet_2 C CXX ASM)

# Use C11 and C++17 standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the Pico SDK
pico_sdk_init()

# Define the executable and its source files for Worksheet 2
add_executable(cap_worksheet_2
    main.c
    protocol.c
)

# Enable USB CDC (stdio over USB) and disable UART stdio
pico_enable_stdio_usb(cap_worksheet_2 1)
pico_enable_stdio_uart(cap_worksheet_2 0)

# Link in the standard library for the Pico
target_link_libraries(cap_worksheet_2 pico_stdlib)

# Produce UF2, HEX, BIN and MAP outputs
pico_add_extra_outputs(cap_worksheet_2)
