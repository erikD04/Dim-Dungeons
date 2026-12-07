
cmake_minimum_required(VERSION 3.20)

project(DimDungeons LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)

add_executable(dim-dungeons src/main.cpp src/level.cpp)

target_link_libraries(dim-dungeons PRIVATE PkgConfig::RAYLIB)
