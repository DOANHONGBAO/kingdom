cmake_minimum_required(VERSION 3.24)
project(Kingdom VERSION 0.1.0 LANGUAGES C CXX)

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

add_library(simulation src/world/World.cpp src/gameplay/Game.cpp src/ai/Orders.cpp)
target_include_directories(simulation PUBLIC src)
target_link_libraries(simulation PRIVATE nlohmann_json::nlohmann_json)
if(MINGW)
    target_link_options(simulation INTERFACE -static)
endif()
if(MSVC)
    target_compile_options(simulation PUBLIC /utf-8 /W4)
else()
    target_compile_options(simulation PUBLIC -Wall -Wextra -Wpedantic)
endif()
add_executable(Kingdom src/main.cpp src/render/Preview.cpp src/core/Session.cpp
    src/render/Battlefield.cpp src/render/Sprites.cpp src/ui/Hud.cpp)
target_link_libraries(Kingdom PRIVATE kingdom_assets simulation)
target_compile_definitions(Kingdom PRIVATE KINGDOM_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")

# The portable build is allow-listed. Local mappings and reference installs stay outside.
install(TARGETS Kingdom RUNTIME DESTINATION . COMPONENT Game)
install(FILES data/terrain.json data/units.json data/monsters_bosses.json
              data/asset_manifest.example.json DESTINATION data COMPONENT Game)
install(FILES data/maps/map1.json DESTINATION data/maps COMPONENT Game)
install(DIRECTORY assets_cc0/ninja_adventure DESTINATION assets_cc0 COMPONENT Game
        FILES_MATCHING PATTERN "*.png" PATTERN "LICENSE.txt" PATTERN "README.md")
install(FILES assets_custom/buildings/gold_mine.png
              assets_custom/buildings/iron_mine.png assets_custom/buildings/diamond_mine.png
        DESTINATION assets_custom/buildings COMPONENT Game)
install(FILES assets_custom/units/archer.png assets_custom/units/miner.png assets_custom/units/sword.png
        DESTINATION assets_custom/units COMPONENT Game)
install(FILES assets_local/tiny/orc.png assets_local/tiny/demon_a.png
        DESTINATION assets_local/tiny COMPONENT Game OPTIONAL)
install(FILES "${raylib_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME raylib.txt COMPONENT Game)
install(FILES "${json_SOURCE_DIR}/LICENSE.MIT" DESTINATION licenses RENAME nlohmann-json.txt COMPONENT Game)

option(KINGDOM_DEV "Enable developer diagnostics in optimized builds" OFF)
if(KINGDOM_DEV OR CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_CONFIGURATION_TYPES)
    FetchContent_Declare(imgui
        URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.92.5
        URL_HASH SHA256=0eb50fe9aeba1a51f96b5843c7f630a32ed2e9362d693c61b87e4fa870cf826d)
    FetchContent_Declare(rlimgui
        URL https://codeload.github.com/raylib-extras/rlImGui/tar.gz/refs/tags/Raylib_5_5
        URL_HASH SHA256=bd17efbc416b9c21ade60c32a59bbcc692b953c94623d49ba0e98eb2a93a0ad7)
    FetchContent_MakeAvailable(imgui rlimgui)
    add_library(debug_ui STATIC EXCLUDE_FROM_ALL
        ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${rlimgui_SOURCE_DIR}/rlImGui.cpp)
    target_include_directories(debug_ui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${rlimgui_SOURCE_DIR})
    target_link_libraries(debug_ui PUBLIC raylib)
    target_compile_definitions(debug_ui PUBLIC KINGDOM_DEV=1)
    target_link_libraries(Kingdom PRIVATE "$<$<OR:$<CONFIG:Debug>,$<BOOL:${KINGDOM_DEV}>>:debug_ui>")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(asset_tests tests/assets_test.cpp)
    target_link_libraries(asset_tests PRIVATE kingdom_assets)
    add_test(NAME manifest COMMAND asset_tests)
    add_test(NAME textures COMMAND asset_tests --gpu)
    add_test(NAME preview COMMAND Kingdom --smoke)
    add_test(NAME battle COMMAND Kingdom --battle-test)
    set_tests_properties(preview textures battle PROPERTIES TIMEOUT 30)
    foreach(suite IN ITEMS world gameplay)
        add_executable(${suite}_tests tests/${suite}_test.cpp)
        target_link_libraries(${suite}_tests PRIVATE simulation)
        add_test(NAME ${suite} COMMAND ${suite}_tests "${CMAKE_SOURCE_DIR}/data")
    endforeach()
    if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
        add_test(NAME repository COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/repository.ps1")
        # These local index queries need no injected Git command-line config.
        # Windows process wrappers can drop empty GIT_CONFIG_VALUE_n entries.
        set_tests_properties(repository PROPERTIES ENVIRONMENT "GIT_CONFIG_COUNT=0")
    endif()
endif()
