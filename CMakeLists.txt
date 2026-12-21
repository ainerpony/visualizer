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

add_executable(main main.cc ./extern/tinyfd/tinyfiledialogs.c)
)

target_include_directories(main PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/tinyfd"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/raylib/examples/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/taglib"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/taglib/taglib"
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/taglib/taglib/toolkit"
)

target_link_libraries(main PRIVATE raylib tag)

add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${ASSET_FILES}
        "$<TARGET_FILE_DIR:main>"
    COMMENT "Copying assets to executable output..."
)