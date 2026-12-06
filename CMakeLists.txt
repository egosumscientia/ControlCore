cmake_minimum_required(VERSION 3.20)
project(ControlCore LANGUAGES CXX)

add_library(controlcore_sim INTERFACE)
target_include_directories(controlcore_sim INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(controlcore_sim INTERFACE cxx_std_20)

add_executable(test_simulation tests/test_simulation.cpp)
target_link_libraries(test_simulation PRIVATE controlcore_sim)
target_compile_options(test_simulation PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME b6_simulation COMMAND test_simulation)
