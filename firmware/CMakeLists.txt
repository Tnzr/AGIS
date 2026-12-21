cmake_minimum_required(VERSION 3.16)
project(agis_firmware_host CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(agis_core
    core/src/controller.cpp
    core/src/json.cpp
    core/src/pid.cpp
)
target_include_directories(agis_core PUBLIC core/include)
target_compile_options(agis_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(agis-host-sim host/main.cpp)
target_link_libraries(agis-host-sim PRIVATE agis_core)

add_executable(agis-core-test test_core.cpp)
target_link_libraries(agis-core-test PRIVATE agis_core)

enable_testing()
add_test(NAME agis-core-test COMMAND agis-core-test)
