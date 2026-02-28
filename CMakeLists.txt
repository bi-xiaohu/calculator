cmake_minimum_required(VERSION 3.20)
project(calculator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(calculator src/main.cpp src/calculator.cpp)

# Tests
find_package(Catch2 3 REQUIRED)
add_executable(tests tests/test_calculator.cpp src/calculator.cpp)
target_link_libraries(tests PRIVATE Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(tests)
