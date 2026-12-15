cmake_minimum_required(VERSION 3.20)
project(database LANGUAGES CXX)

# This project is built with clang++ so the compiler matches .clangd, the
# compile_commands.json database and .clang-format.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR
        "database is built with clang++, but CMake picked ${CMAKE_CXX_COMPILER_ID} "
        "(${CMAKE_CXX_COMPILER}).\n"
        "Configure with: cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Emits build/compile_commands.json for clangd and clang-tidy, and links it at
# the repository root where language servers look for it.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
file(RELATIVE_PATH _compile_db "${CMAKE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/compile_commands.json")
file(CREATE_LINK "${_compile_db}" "${CMAKE_SOURCE_DIR}/compile_commands.json" SYMBOLIC)

add_executable(database
    src/main.c++
    src/Storage/Field/Field.c++
)

target_include_directories(database PRIVATE Include)

target_compile_options(database PRIVATE -Wall -Wextra -Wpedantic)
