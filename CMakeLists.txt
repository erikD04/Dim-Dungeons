
cmake_minimum_required(VERSION 3.20)

project(DimDungeons LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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

if(EMSCRIPTEN)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(PLATFORM Web CACHE STRING "raylib platform" FORCE)
    set(OPENGL_VERSION "ES 2.0" CACHE STRING "raylib graphics API" FORCE)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
    FetchContent_Declare(raylib
        URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
        URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
    )
    FetchContent_MakeAvailable(raylib)
    target_link_libraries(dim-dungeons PRIVATE raylib)
    set_target_properties(dim-dungeons PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_compile_options(dim-dungeons PRIVATE -fexceptions)
    target_link_options(dim-dungeons PRIVATE -fexceptions -sMIN_WEBGL_VERSION=1 -sMAX_WEBGL_VERSION=1)

    set(shell "${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html")
    target_link_options(dim-dungeons PRIVATE "SHELL:--shell-file \"${shell}\"")
    set_property(TARGET dim-dungeons APPEND PROPERTY LINK_DEPENDS "${shell}")

    file(GLOB_RECURSE runtime_assets CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels/*.txt"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/textures/*.png")
    foreach(runtime_asset IN LISTS runtime_assets)
        set(asset "${CMAKE_CURRENT_SOURCE_DIR}/${runtime_asset}")
        target_link_options(dim-dungeons PRIVATE "SHELL:--preload-file \"${asset}@/${runtime_asset}\"")
        set_property(TARGET dim-dungeons APPEND PROPERTY LINK_DEPENDS "${asset}")
    endforeach()
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)
    target_link_libraries(dim-dungeons PRIVATE PkgConfig::RAYLIB)
endif()
