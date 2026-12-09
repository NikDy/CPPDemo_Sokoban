cmake_minimum_required(VERSION 3.15)
project(OrigamiSokoban CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(game ${SOURCES})

set(TP ${CMAKE_SOURCE_DIR}/third_party)
target_include_directories(game PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${TP}/include
    ${TP}/include/raylib)
target_link_libraries(game PRIVATE
    ${TP}/lib/raylib/raylib.lib
    ${TP}/lib/enet/enet64.lib
    opengl32 gdi32 user32 shell32 winmm ws2_32)
target_compile_options(game PRIVATE /utf-8)
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:game>/assets
    COMMENT "Copying assets")