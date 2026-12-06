cmake_minimum_required(VERSION 3.20)
project(ControlCore LANGUAGES CXX)

add_library(controlcore_sim INTERFACE)
target_include_directories(controlcore_sim INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(controlcore_sim INTERFACE cxx_std_20)

add_executable(test_simulation tests/test_simulation.cpp)
target_link_libraries(test_simulation PRIVATE controlcore_sim)
target_compile_options(test_simulation PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_motors tests/test_motors.cpp)
target_link_libraries(test_motors PRIVATE controlcore_sim)
target_compile_options(test_motors PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_power tests/test_power.cpp)
target_link_libraries(test_power PRIVATE controlcore_sim)
target_compile_options(test_power PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_emulation tests/test_emulation.cpp)
target_link_libraries(test_emulation PRIVATE controlcore_sim)
target_compile_options(test_emulation PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_peripherals tests/test_peripherals.cpp)
target_link_libraries(test_peripherals PRIVATE controlcore_sim)
target_compile_options(test_peripherals PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_config tests/test_config.cpp)
target_link_libraries(test_config PRIVATE controlcore_sim)
target_include_directories(test_config PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_compile_options(test_config PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_diagnostics tests/test_diagnostics.cpp)
target_link_libraries(test_diagnostics PRIVATE controlcore_sim)
target_include_directories(test_diagnostics PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_compile_options(test_diagnostics PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_control tests/test_control.cpp)
target_link_libraries(test_control PRIVATE controlcore_sim)
target_compile_options(test_control PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_protocols tests/test_protocols.cpp)
target_link_libraries(test_protocols PRIVATE controlcore_sim)
target_compile_options(test_protocols PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_platform tests/test_platform.cpp)
target_link_libraries(test_platform PRIVATE controlcore_sim)
target_include_directories(test_platform PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_compile_options(test_platform PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_family_runtime tests/test_family_runtime.cpp)
target_link_libraries(test_family_runtime PRIVATE controlcore_sim)
target_compile_options(test_family_runtime PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_communication tests/test_communication.cpp)
target_link_libraries(test_communication PRIVATE controlcore_sim)
target_include_directories(test_communication PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_compile_options(test_communication PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_firmware tests/test_firmware.cpp)
target_link_libraries(test_firmware PRIVATE controlcore_sim)
target_compile_options(test_firmware PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_integration_link tests/test_integration_link.cpp)
target_link_libraries(test_integration_link PRIVATE controlcore_sim)
target_compile_options(test_integration_link PRIVATE -Wall -Wextra -Wpedantic)

add_executable(test_robustness tests/test_robustness.cpp)
target_link_libraries(test_robustness PRIVATE controlcore_sim)
target_compile_options(test_robustness PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME b6_simulation COMMAND test_simulation)
add_test(NAME b7_motors COMMAND test_motors)
add_test(NAME b8_power COMMAND test_power)
add_test(NAME b9_emulation COMMAND test_emulation)
add_test(NAME b10_peripherals COMMAND test_peripherals)
add_test(NAME b17_config COMMAND test_config)
add_test(NAME b18_diagnostics COMMAND test_diagnostics)
add_test(NAME b19_communication COMMAND test_communication)
add_test(NAME b14_multifamily_control COMMAND test_control)
add_test(NAME b19_industrial_protocols COMMAND test_protocols)
add_test(NAME b19_virtual_platforms COMMAND test_platform)
add_test(NAME b21_family_catalog COMMAND test_family_runtime)
add_test(NAME b24_firmware COMMAND test_firmware)
add_test(NAME b25_integration_link COMMAND test_integration_link)
add_test(NAME b27_robustness COMMAND test_robustness)
