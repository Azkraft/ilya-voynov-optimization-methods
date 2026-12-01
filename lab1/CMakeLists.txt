cmake_minimum_required(VERSION 3.10)
project(lab1_orders_of_smallness LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab1
    main.cpp
)

target_compile_options(lab1 PRIVATE
    -Wall -Wextra -Wpedantic -O2
)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(lab1 PRIVATE -Wno-unused-parameter)
endif()