cmake_minimum_required(VERSION 3.16)
project(lab1_orders LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab1 main.cpp)
target_compile_options(lab1 PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME lab1_self_tests COMMAND lab1 --test)
