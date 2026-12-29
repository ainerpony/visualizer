cmake_minimum_required(VERSION 3.26)
project(MusicVisualizer C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(
    "$<$<C_COMPILER_ID:MSVC>:/utf-8;/MP>"
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8;/MP>"
)

# --- Setup raylib and taglib ---
set(BUILD_TESTING  OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_BINDINGS OFF CACHE BOOL "" FORCE)

add_subdirectory(extern/raylib)
add_subdirectory(extern/taglib)
# ---

add_executable(visualizer
    ${CMAKE_CURRENT_SOURCE_DIR}/src/win_titlebar.c
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/tinyfd/tinyfiledialogs.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cc
)
target_compile_definitions(visualizer PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    $<$<CONFIG:Release>:RELEASE>
)

# --- Generate resources header file ---
set(BUNDLE_H_PATH ${CMAKE_BINARY_DIR}/bundle.h)
set(RES_PATH
    "./resources/shaders/glsl300/rounded_rect.fs"
    "./resources/shaders/glsl300/spectrum_color.fs"
    "./resources/shaders/glsl300/glow.fs"
    "./resources/shaders/glsl300/rounded_triangle.fs"
    "./resources/shaders/glsl300/rounded_rectangle.fs"
    "./resources/shaders/glsl300/bloom_blur.fs"
    "./resources/shaders/glsl300/bloom_composite.fs"
    "./resources/shaders/glsl300/bloom_bright.fs"
    "./resources/fonts/Inter-28pt-Medium.ttf"
)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/GenResHeader.cmake)
gen_res_header("${BUNDLE_H_PATH}" "${RES_PATH}")

target_include_directories(visualizer PRIVATE "${CMAKE_BINARY_DIR}")
# ---

target_include_directories(visualizer PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/tinyfd"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/raylib/examples/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/taglib"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/taglib/taglib"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/taglib/taglib/toolkit"
)

target_link_libraries(visualizer PRIVATE raylib tag)

set(COPY_ASSET_FOLDER ${CMAKE_COMMAND} -E copy_directory_if_different "${CMAKE_CURRENT_SOURCE_DIR}/resources" "$<TARGET_FILE_DIR:visualizer>/resources")
add_custom_command(TARGET visualizer POST_BUILD
    COMMAND "$<$<CONFIG:Debug>:${COPY_ASSET_FOLDER}>"
    COMMAND_EXPAND_LISTS
    VERBATIM
)