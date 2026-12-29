cmake_minimum_required(VERSION 3.14)
project(DataForge VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(dataforge src/main.cpp)
target_include_directories(dataforge PRIVATE src)

add_executable(test_dataforge tests/test_dataforge.cpp)
target_include_directories(test_dataforge PRIVATE src)

enable_testing()
add_test(NAME DataForgeUnitTests COMMAND test_dataforge)

