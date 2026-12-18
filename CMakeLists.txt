cmake_minimum_required(VERSION 3.16)

if(NOT TARGET pico_stdlib)
    message(FATAL_ERROR "Initialize the Pico SDK before adding pico_toolkit.")
endif()

add_subdirectory(pico_core)
add_subdirectory(pico_net)
add_subdirectory(pico_mqtt EXCLUDE_FROM_ALL)
