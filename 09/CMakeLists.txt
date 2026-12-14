cmake_minimum_required(VERSION 3.22)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# set(CMAKE_BUILD_TYPE "RelWithDebInfo")
set(CMAKE_BUILD_TYPE "Debug")

project(
  AOC2026
  VERSION 0.10
  DESCRIPTION "Advent of Code 2026"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)

add_executable(AOC main_p2.cc)

add_subdirectory(../cpputil ${CMAKE_CURRENT_BINARY_DIR}/cpputil)
target_link_libraries(AOC cpputil)

add_subdirectory(../eigen ${CMAKE_CURRENT_BINARY_DIR}/eigen)
target_link_libraries (AOC Eigen3::Eigen)

