cmake_minimum_required(VERSION 3.12)

# Pimoroni Interstate 75W (RP2350 / Pico 2 W) driving a 64x32 Hub75 panel.
set(PICO_PLATFORM rp2350-arm-s)
set(PICO_BOARD pico2_w)

set(NAME padel-scoreboard)

include(pimoroni_pico_import.cmake)
include(pico_sdk_import.cmake)

project(${NAME} C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(${NAME}
    src/main.cpp
    src/panel_hub75.cpp
    src/panel_text.cpp
    src/scoreboard_view.cpp
    src/diagnostics.cpp
    src/match.cpp
    src/protocol.cpp
    src/ble_link.cpp
    src/animations.cpp
)

target_include_directories(${NAME} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src)

include(common/pimoroni_i2c)
include(common/pimoroni_bus)
include(libraries/pico_graphics/pico_graphics)
include(libraries/interstate75/interstate75)

target_link_libraries(${NAME}
    hub75
    button
    pico_stdlib
    pico_graphics
    hardware_pwm
    # BLE peripheral on the CYW43439; poll mode keeps BTstack on the main loop.
    pico_cyw43_arch_none
    pico_btstack_ble
    pico_btstack_cyw43
)

# padel_scoreboard.h (ATT database + handle names) from the .gatt file.
pico_btstack_make_gatt_header(${NAME} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/src/padel_scoreboard.gatt")

pico_add_extra_outputs(${NAME})

# USB serial for logs (and so picotool can reboot the board without BOOTSEL).
pico_enable_stdio_uart(${NAME} 0)
pico_enable_stdio_usb(${NAME} 1)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/${NAME}.uf2
    DESTINATION .
)

set(CPACK_PACKAGE_FILE_NAME ${NAME})
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_GENERATOR "ZIP" "TGZ")
include(CPack)
