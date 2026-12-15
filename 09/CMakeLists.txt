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

add_executable(AOC main_p2_2.cc)

add_subdirectory(../cpputil ${CMAKE_CURRENT_BINARY_DIR}/cpputil)
target_link_libraries(AOC cpputil)

add_subdirectory(../eigen ${CMAKE_CURRENT_BINARY_DIR}/eigen)
target_link_libraries (AOC Eigen3::Eigen)


# Real-time visualizer for make_loop(): cmake -B build -DVIZ=ON
# Then run ./build/AOC and ./build/viz_viewer (in either order).
option(VIZ "Instrument make_loop() and build the SDL2 viewer" OFF)
if(VIZ)
  target_compile_definitions(AOC PRIVATE VIZ)
  find_package(SDL2 REQUIRED)
  find_package(SDL2_ttf REQUIRED)
  add_executable(viz_viewer viz/viewer.cc)
  target_link_libraries(viz_viewer SDL2::SDL2 SDL2_ttf::SDL2_ttf)
endif()
