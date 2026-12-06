
cmake_minimum_required(VERSION 3.24)

project(battlesnake_starter_cpp
    VERSION 1.0.0
    LANGUAGES CXX
)

# C++ standard
add_executable(battlesnake_starter_cpp
    src/main.cpp
    src/battlesnake.cpp
    src/logic.cpp
)

target_compile_features(battlesnake_starter_cpp PRIVATE cxx_std_20)

# Header directories
target_include_directories(battlesnake_starter_cpp
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

# Compiler warnings
if(MSVC)
    target_compile_options(battlesnake_starter_cpp PRIVATE
        /W4
    )
else()
    target_compile_options(battlesnake_starter_cpp PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Debug configuration
target_compile_definitions(battlesnake_starter_cpp PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
)

# Export compilation database for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default build type (for single-configuration generators)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
