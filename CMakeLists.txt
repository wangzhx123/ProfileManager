cmake_minimum_required(VERSION 3.17)
project(ProfileManager CXX)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# Include directories
include_directories(src)

# Header-only library
add_library(holyhigh INTERFACE)
target_include_directories(holyhigh INTERFACE src)

# Demo executable
add_executable(demo examples/demo.cpp)
target_link_libraries(demo holyhigh)

# Test executable
add_executable(test_profile_manager tests/test_profile_manager.cpp)
target_link_libraries(test_profile_manager holyhigh)