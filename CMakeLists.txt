cmake_minimum_required(VERSION 3.21)
project(TicTacToe VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

# Shared warning flags. Our targets link this, so Qt's own code is not affected.
add_library(ttt_warnings INTERFACE)
if(MSVC)
    target_compile_options(ttt_warnings INTERFACE /W4)
else()
    target_compile_options(ttt_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

enable_testing()
add_subdirectory(src/core)
add_subdirectory(tests)
