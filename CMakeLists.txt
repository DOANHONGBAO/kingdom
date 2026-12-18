cmake_minimum_required(VERSION 3.24)
project(Kingdom VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
# Kingdom uses PNG and WAV/OGG. Omit raylib's unused tracker decoder.
set(SUPPORT_FILEFORMAT_MOD OFF CACHE BOOL "" FORCE)
set(SUPPORT_CLIPBOARD_IMAGE OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)

FetchContent_Declare(raylib
    URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
    URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa)
FetchContent_MakeAvailable(raylib json)
# raylib 5.5's config parser includes both branches of the skinning #ifdef.
get_target_property(raylib_defs raylib COMPILE_DEFINITIONS)
if("RL_SUPPORT_MESH_GPU_SKINNING" IN_LIST raylib_defs)
    list(REMOVE_ITEM raylib_defs MAX_MESH_VERTEX_BUFFERS=7)
else()
    list(REMOVE_ITEM raylib_defs MAX_MESH_VERTEX_BUFFERS=9)
endif()
set_property(TARGET raylib PROPERTY COMPILE_DEFINITIONS "${raylib_defs}")

add_library(kingdom_assets src/assets/AssetManager.cpp src/assets/Procedural.cpp)
target_include_directories(kingdom_assets PUBLIC src)
target_link_libraries(kingdom_assets PUBLIC raylib PRIVATE nlohmann_json::nlohmann_json)
if(MINGW)
    target_link_options(kingdom_assets INTERFACE -static)
endif()
if(MSVC)
    target_compile_options(kingdom_assets PUBLIC /utf-8 /W4)
else()
    target_compile_options(kingdom_assets PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(Kingdom src/main.cpp src/render/Preview.cpp)
target_link_libraries(Kingdom PRIVATE kingdom_assets)
target_compile_definitions(Kingdom PRIVATE KINGDOM_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")

include(CTest)
if(BUILD_TESTING)
    add_executable(asset_tests tests/assets_test.cpp)
    target_link_libraries(asset_tests PRIVATE kingdom_assets)
    add_test(NAME manifest COMMAND asset_tests)
    add_test(NAME textures COMMAND asset_tests --gpu)
    add_test(NAME preview COMMAND Kingdom --smoke)
    set_tests_properties(preview textures PROPERTIES TIMEOUT 20)
    if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
        add_test(NAME repository COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/repository.ps1")
        # These local index queries need no injected Git command-line config.
        # Windows process wrappers can drop empty GIT_CONFIG_VALUE_n entries.
        set_tests_properties(repository PROPERTIES ENVIRONMENT "GIT_CONFIG_COUNT=0")
    endif()
endif()
