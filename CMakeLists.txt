cmake_minimum_required(VERSION 3.10)
project(RaylibProject CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(main main.cc)

target_include_directories(main PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/raylib/build/raylib/include")

target_link_directories(main PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/raylib/build/raylib/Debug")

target_link_libraries(main PRIVATE raylib winmm)