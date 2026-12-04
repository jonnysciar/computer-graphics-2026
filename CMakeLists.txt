cmake_minimum_required(VERSION 3.12)

project(computer-graphics-2026 LANGUAGES CXX)

include(cmake/settings.cmake)
include(cmake/dependencies.cmake)
include(cmake/shaders.cmake)
include(cmake/assets.cmake)
include(cmake/ClangFormat.cmake)

set(NAME main)

file(GLOB_RECURSE SRCS "${CMAKE_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE HDRS "${CMAKE_SOURCE_DIR}/include/*.hpp")

add_executable(${NAME} ${HDRS} ${SRCS}
        src/Scene/Room7Handler.cpp
        include/Scene/Room7Handler.hpp
        include/Scene/Room5Handler.hpp
        src/Scene/Room5Handler.cpp)
target_include_directories(${NAME} PRIVATE "${CMAKE_SOURCE_DIR}/include")

# Starter
target_link_libraries(${NAME} PRIVATE Starter)

# Shaders
add_dependencies(${NAME} build_shaders)

# Assets
add_dependencies(${NAME} copy_assets)

# Clang-format
target_clangformat_setup(${NAME})