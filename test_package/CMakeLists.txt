cmake_minimum_required(VERSION 4.5 FATAL_ERROR)

set(CMAKE_CXX_MODULE_STD ON)

project(PeriapsisConsumer LANGUAGES CXX)

include(CTest)
find_package(periapsis CONFIG REQUIRED)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE synodic::periapsis synodic::instrumentation)
get_target_property(_instrumentation_policy synodic::instrumentation INTERFACE_INSTRUMENTATION_POLICY)
target_compile_definitions(consumer PRIVATE "EXPECTED_INSTRUMENTATION=${_instrumentation_policy}")

add_test(NAME consumer COMMAND consumer)
