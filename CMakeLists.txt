cmake_minimum_required(VERSION 3.26)
project(MusicVisualizer C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(
    "$<$<C_COMPILER_ID:MSVC>:/utf-8;/MP>"
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8;/MP>"
)

add_subdirectory(raylib)

set(BUILD_TESTING  OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_BINDINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(taglib)

add_executable(main main.cc tinyfiledialogs.c)

target_include_directories(main PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/raylib/examples/core"
)

target_include_directories(main PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/taglib"
    "${CMAKE_CURRENT_SOURCE_DIR}/taglib/taglib"
    "${CMAKE_CURRENT_SOURCE_DIR}/taglib/taglib/toolkit"
)

target_link_libraries(main PRIVATE raylib tag)

set(ASSET_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/Inter-28pt-Medium.ttf"
    "${CMAKE_CURRENT_SOURCE_DIR}/rounded_rect.fs"
    "${CMAKE_CURRENT_SOURCE_DIR}/spectrum_color.fs"
    "${CMAKE_CURRENT_SOURCE_DIR}/glow.fs"
    "${CMAKE_CURRENT_SOURCE_DIR}/rounded_triangle.fs"
    "${CMAKE_CURRENT_SOURCE_DIR}/rounded_rectangle.fs"
)
add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${ASSET_FILES}
        "$<TARGET_FILE_DIR:main>"
    COMMENT "Copying assets to executable output..."
)