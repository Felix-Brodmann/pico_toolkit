cmake_minimum_required(VERSION 3.16)
include("$ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake")

project(pico_toolkit_firmware_tests LANGUAGES C CXX ASM)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
pico_sdk_init()

add_subdirectory(../../pico_core pico_core)
add_subdirectory(../../pico_net pico_net)
add_subdirectory(../../pico_mqtt pico_mqtt)

add_executable(tcp_smoke ../../pico_net/examples/simple_tcp_connection.cpp)
target_link_libraries(tcp_smoke PRIVATE pico_net)

set(PICO_TOOLKIT_TEST_CONFIG "${CMAKE_CURRENT_LIST_DIR}/mqtt_test_config.example.hpp"
    CACHE FILEPATH "Header with Wi-Fi and broker settings for the MQTT test")
configure_file("${PICO_TOOLKIT_TEST_CONFIG}" mqtt_test_config.hpp COPYONLY)
add_executable(mqtt_broker_test ../integration/mqtt/broker_test.cpp)
target_include_directories(mqtt_broker_test PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(mqtt_broker_test PRIVATE pico_mqtt)

foreach(firmware IN ITEMS tcp_smoke mqtt_broker_test)
    pico_enable_stdio_usb(${firmware} 1)
    pico_enable_stdio_uart(${firmware} 0)
    pico_add_extra_outputs(${firmware})
endforeach()
