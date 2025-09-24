# RP2350 Test Application
cmake_minimum_required(VERSION 3.16)

# Set board and platform explicitly
set(PICO_BOARD pico2)
set(PICO_PLATFORM rp2350-arm-s)

# Include pico-sdk
include($ENV{PICO_SDK_PATH}/pico_sdk_init.cmake)

project(rp2350_test_app C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the SDK
pico_sdk_init()

# Create test application executable
add_executable(rp2350_test_app
    simple_test.c
)

# Use custom linker script
pico_set_linker_script(rp2350_test_app ${CMAKE_CURRENT_SOURCE_DIR}/test_app.ld)

# Link libraries
target_link_libraries(rp2350_test_app
    pico_stdlib
    hardware_gpio
)

# Enable USB CDC stdio (for debug output)
pico_enable_stdio_usb(rp2350_test_app 1)
pico_enable_stdio_uart(rp2350_test_app 0)

# Create standard outputs (ELF, BIN, HEX) but not UF2
pico_add_extra_outputs(rp2350_test_app)

# Custom target for binary output
add_custom_target(app_outputs ALL
    DEPENDS rp2350_test_app
    COMMAND ${CMAKE_OBJCOPY} -O binary rp2350_test_app.elf rp2350_test_app.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex rp2350_test_app.elf rp2350_test_app.hex
    COMMENT "Generating application binary and hex files"
)