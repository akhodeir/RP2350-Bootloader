# RP2350 Boot3 Bootloader
cmake_minimum_required(VERSION 3.16)

# Set board and platform explicitly
set(PICO_BOARD pico2)
set(PICO_PLATFORM rp2350-arm-s)

# Include pico-sdk
include($ENV{PICO_SDK_PATH}/pico_sdk_init.cmake)

project(rp2350_bootloader C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the SDK
pico_sdk_init()

# Create bootloader executable
add_executable(rp2350_bootloader
    bootloader_main.c
    usb_descriptors.c
)

# Include current directory for headers
target_include_directories(rp2350_bootloader PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Link libraries
target_link_libraries(rp2350_bootloader
    pico_stdlib
    hardware_gpio
    hardware_flash
    hardware_watchdog
    pico_unique_id
    tinyusb_device
    tinyusb_board
)

# Enable USB CDC stdio
pico_enable_stdio_usb(rp2350_bootloader 1)
pico_enable_stdio_uart(rp2350_bootloader 0)

# Create standard outputs (ELF, BIN, HEX)
pico_add_extra_outputs(rp2350_bootloader)

# Custom target for additional outputs
add_custom_target(bootloader_outputs ALL
    DEPENDS rp2350_bootloader
    COMMAND ${CMAKE_OBJCOPY} -O binary rp2350_bootloader.elf rp2350_bootloader.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex rp2350_bootloader.elf rp2350_bootloader.hex
    COMMENT "Generating bootloader binary and hex files"
)