
cmake_minimum_required(VERSION 3.20)

project(DimDungeons LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)

add_executable(dim-dungeons
    src/main.cpp
    src/Campaign.cpp
    src/Collision.cpp
    src/EnemyAI.cpp
    src/GameController.cpp
    src/LevelHandler.cpp
    src/LightAbilities.cpp
    src/LightingHandler.cpp
    src/LightResource.cpp
    src/Pathfinding.cpp
    src/PlayerHandler.cpp
    src/Renderer.cpp
    src/UIHandler.cpp
    src/Visibility.cpp
)

option(DIM_DUNGEONS_DEV_CONTROLS "Enable developer visualization controls" ON)
if(DIM_DUNGEONS_DEV_CONTROLS)
    target_compile_definitions(dim-dungeons PRIVATE DIM_DUNGEONS_DEV_CONTROLS)
endif()

target_link_libraries(dim-dungeons PRIVATE PkgConfig::RAYLIB)
