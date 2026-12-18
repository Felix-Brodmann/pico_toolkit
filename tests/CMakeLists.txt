cmake_minimum_required(VERSION 3.16)
project(pico_toolkit_tests LANGUAGES CXX)

include(CTest)
include(FetchContent)
find_package(doctest 2.4 CONFIG QUIET)
if(NOT TARGET doctest::doctest)
    FetchContent_Declare(doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.4.12
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(doctest)
endif()

add_subdirectory(../pico_core pico_core)
add_library(mqtt_codec STATIC
    ../pico_mqtt/src/mqtt_encoder.cpp
    ../pico_mqtt/src/mqtt_parser.cpp
)
target_include_directories(mqtt_codec PUBLIC ../pico_mqtt/include)
target_link_libraries(mqtt_codec PUBLIC pico_core)
target_compile_features(mqtt_codec PUBLIC cxx_std_20)

foreach(component IN ITEMS encoder parser)
    add_executable(test_mqtt_${component} unit/mqtt/test_${component}.cpp)
    target_link_libraries(test_mqtt_${component} PRIVATE mqtt_codec doctest::doctest)
    add_test(NAME mqtt_${component} COMMAND test_mqtt_${component})
endforeach()

add_executable(test_mqtt_client unit/mqtt/test_client.cpp ../pico_mqtt/src/mqtt_client.cpp)
target_include_directories(test_mqtt_client PRIVATE support ../pico_net/include)
target_link_libraries(test_mqtt_client PRIVATE mqtt_codec doctest::doctest)
add_test(NAME mqtt_client COMMAND test_mqtt_client)
