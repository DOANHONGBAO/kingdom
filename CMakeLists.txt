cmake_minimum_required(VERSION 3.24)
project(Kingdom VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN) # The browser build, see docs/WEB.md.
    set(PLATFORM Web CACHE STRING "" FORCE)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    add_compile_options(-fwasm-exceptions)
    add_link_options(-fwasm-exceptions)
endif()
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

add_library(arena_sim src/arena/Hazards.cpp src/arena/Terrain.cpp src/arena/HeroTrees.cpp src/arena/Goals.cpp src/arena/Weapons.cpp src/arena/Exploration.cpp src/arena/Run.cpp src/arena/Spells.cpp src/arena/Foes.cpp src/arena/Escorts.cpp src/arena/Bosses.cpp src/arena/Sea.cpp src/arena/Reaper.cpp src/arena/Scorpion.cpp src/arena/Dragon.cpp src/arena/Slime.cpp src/arena/BlackSun.cpp src/arena/Recruits.cpp src/arena/Omens.cpp
    src/arena/Levels.cpp src/arena/Evolution.cpp src/arena/Records.cpp src/arena/Room.cpp src/arena/History.cpp src/arena/Score.cpp src/arena/Modes.cpp src/arena/Web.cpp)
target_include_directories(arena_sim PUBLIC src)
target_link_libraries(arena_sim PUBLIC nlohmann_json::nlohmann_json)
if(MINGW)
    target_link_options(arena_sim INTERFACE -static)
endif()
if(MSVC)
    target_compile_options(arena_sim PUBLIC /utf-8 /W4)
else()
    target_compile_options(arena_sim PUBLIC -Wall -Wextra -Wpedantic)
endif()
file(GLOB manners CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/arena/manners/*.cpp")
add_executable(Kingdom src/arena/GoalBoard.cpp src/arena/Pacts.cpp src/arena/WeaponArt.cpp src/arena/Armory.cpp src/arena/ExplorationArt.cpp src/arena/Main.cpp src/arena/Art.cpp src/arena/Sprites.cpp
    src/arena/Fx.cpp src/arena/BossFx.cpp src/arena/RangerMagic.cpp src/arena/MeleeFlair.cpp src/arena/BloodTech.cpp ${manners} src/arena/Views.cpp src/arena/Title.cpp src/arena/Tree.cpp src/arena/Bag.cpp src/arena/Squad.cpp src/arena/Save.cpp
    src/arena/Dice.cpp src/arena/OmenArt.cpp src/arena/BossArt.cpp src/arena/SeaArt.cpp src/arena/ReaperArt.cpp src/arena/ScorpionArt.cpp src/arena/DragonArt.cpp src/arena/SlimeArt.cpp src/arena/BlackSunArt.cpp src/arena/LordArt.cpp src/arena/EscortArt.cpp src/arena/LevelArt.cpp src/arena/FormArt.cpp src/arena/Morph.cpp src/arena/OmenViews.cpp
    src/arena/ModeViews.cpp src/arena/HistoryViews.cpp src/arena/RankViews.cpp src/arena/Jukebox.cpp src/arena/Sounds.cpp src/arena/SpellArt.cpp)
target_link_libraries(Kingdom PRIVATE arena_sim raylib)
if(NOT MSVC) # A fix for raylib 5.5, explained in Batch.cpp.
    target_sources(Kingdom PRIVATE src/arena/Batch.cpp)
    target_link_options(Kingdom PRIVATE -Wl,--wrap=rlSetTexture)
endif()
target_compile_definitions(Kingdom PRIVATE KINGDOM_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
option(KINGDOM_DEV "Show diagnostics with F1" OFF)
if(KINGDOM_DEV)
    target_compile_definitions(Kingdom PRIVATE KINGDOM_DEV=1)
endif()

# A local launch can use the sibling assets_local directory. Never bundle extracted images.
if(EMSCRIPTEN)
    file(GLOB item_assets CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets_custom/items/*" "${CMAKE_SOURCE_DIR}/assets_custom/spells/*")
    file(GLOB sound_assets CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets_custom/sfx/*" "${CMAKE_SOURCE_DIR}/assets_custom/sfx/boss/*" "${CMAKE_SOURCE_DIR}/assets_custom/fx/*" "${CMAKE_SOURCE_DIR}/assets_custom/fx/boss/*" "${CMAKE_SOURCE_DIR}/assets_custom/fx/boss/abyss/*")
    set_target_properties(Kingdom PROPERTIES OUTPUT_NAME index SUFFIX .html
        LINK_DEPENDS "${CMAKE_SOURCE_DIR}/web/shell.html;${CMAKE_SOURCE_DIR}/data/arena.json;${CMAKE_SOURCE_DIR}/data/music.json;${item_assets};${sound_assets}")
    target_link_options(Kingdom PRIVATE -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB
        -sFORCE_FILESYSTEM -sEXPORTED_RUNTIME_METHODS=HEAPF32 -sENVIRONMENT=web --shell-file "${CMAKE_SOURCE_DIR}/web/shell.html")
    # Named one by one, so that nothing from assets_local can ever get in.
    foreach(part data/arena.json data/music.json assets_custom/maps assets_custom/cast assets_custom/bosses assets_custom/foes
                 assets_custom/fonts assets_custom/heroes assets_custom/fx assets_custom/items assets_custom/sfx assets_custom/spells)
        target_link_options(Kingdom PRIVATE "SHELL:--preload-file \"${CMAKE_SOURCE_DIR}/${part}@/${part}\"")
    endforeach()
    # The music is not in index.data. The game fetches each track when it is first needed.
    install(FILES "${CMAKE_BINARY_DIR}/index.html" "${CMAKE_BINARY_DIR}/index.js" "${CMAKE_BINARY_DIR}/index.wasm"
        "${CMAKE_BINARY_DIR}/index.data" web/_headers web/board.js web/boss.js DESTINATION . COMPONENT Web)
    install(DIRECTORY assets_cc0/music DESTINATION assets_cc0 COMPONENT Web)
    install(FILES "${raylib_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME raylib.txt COMPONENT Web)
    install(FILES "${json_SOURCE_DIR}/LICENSE.MIT" DESTINATION licenses RENAME nlohmann-json.txt COMPONENT Web)
    install(FILES assets_custom/fonts/OFL.txt DESTINATION licenses RENAME VT323.txt COMPONENT Web)
    install(FILES assets_custom/foes/LICENSE.txt DESTINATION licenses RENAME ninja-adventure.txt COMPONENT Web)
    return()
endif()
install(TARGETS Kingdom RUNTIME DESTINATION . COMPONENT Game)
install(FILES data/arena.json data/music.json DESTINATION data COMPONENT Game)
# Drawn for this project by tools/draw_maps.py, so these may ship.
install(DIRECTORY assets_custom/maps assets_custom/items assets_custom/spells DESTINATION assets_custom COMPONENT Game)
# Drawn for this project by tools/draw_monsters.py, draw_warband.py and others, so these may ship.
install(DIRECTORY assets_custom/cast assets_custom/bosses DESTINATION assets_custom COMPONENT Game)
# CC0 art and drawings of this project, see tools/import_foes.py. Fallback for keys missing in cast.
install(DIRECTORY assets_custom/foes DESTINATION assets_custom COMPONENT Game)
# VT323 is under the SIL Open Font License, which travels with it.
install(DIRECTORY assets_custom/fonts DESTINATION assets_custom COMPONENT Game)
# Drawn for this project by tools/draw_heroes.py, so these may ship.
install(DIRECTORY assets_custom/heroes DESTINATION assets_custom COMPONENT Game)
# Drawn for this project by tools/draw_effects.py, so it may ship.
install(DIRECTORY assets_custom/fx DESTINATION assets_custom COMPONENT Game)
install(DIRECTORY assets_custom/sfx DESTINATION assets_custom COMPONENT Game)
# Public domain (CC0) music. Its README names the composers and sources.
install(DIRECTORY assets_cc0/music DESTINATION assets_cc0 COMPONENT Game)
install(FILES "${raylib_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME raylib.txt COMPONENT Game)
install(FILES "${json_SOURCE_DIR}/LICENSE.MIT" DESTINATION licenses RENAME nlohmann-json.txt COMPONENT Game)
install(DIRECTORY docs/release/licenses/ DESTINATION licenses COMPONENT Game) # Parts of the compiler inside the program.
install(FILES LICENSE DESTINATION . RENAME LICENSE.txt COMPONENT Game)
install(FILES docs/release/HUONG-DAN.txt DESTINATION . COMPONENT Game)

include(CTest)
if(BUILD_TESTING)
    add_executable(arena_tests tests/arena_test.cpp src/arena/Save.cpp)
    target_link_libraries(arena_tests PRIVATE arena_sim)
    add_test(NAME campaign COMMAND arena_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(balance_tests tests/balance_test.cpp)
    target_link_libraries(balance_tests PRIVATE arena_sim)
    add_test(NAME balance COMMAND balance_tests "${CMAKE_SOURCE_DIR}/data" 21 loot)
    add_executable(walk tests/walk.cpp)
    target_link_libraries(walk PRIVATE arena_sim)
    add_executable(play tests/play.cpp src/arena/Save.cpp) # A gauge too: an ordinary player with the deck of a real campaign.
    target_link_libraries(play PRIVATE arena_sim)
    add_executable(duel tests/duel.cpp) # A gauge, not a test. See the head of the file.
    target_link_libraries(duel PRIVATE arena_sim)
    add_executable(omens_tests tests/omens_test.cpp)
    target_link_libraries(omens_tests PRIVATE arena_sim)
    add_test(NAME omens COMMAND omens_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(elements_tests tests/elements_test.cpp)
    target_link_libraries(elements_tests PRIVATE arena_sim)
    add_test(NAME elements COMMAND elements_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(music_tests tests/music_test.cpp)
    target_link_libraries(music_tests PRIVATE arena_sim)
    add_test(NAME music COMMAND music_tests "${CMAKE_SOURCE_DIR}")
    add_executable(weapons_tests tests/weapons_test.cpp)
    target_link_libraries(weapons_tests PRIVATE arena_sim)
    add_test(NAME weapons COMMAND weapons_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(rules_tests tests/rules_test.cpp src/arena/Save.cpp)
    target_link_libraries(rules_tests PRIVATE arena_sim)
    add_test(NAME rules COMMAND rules_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(modes_tests tests/modes_test.cpp src/arena/Save.cpp)
    target_link_libraries(modes_tests PRIVATE arena_sim)
    add_test(NAME modes COMMAND modes_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(history_tests tests/history_test.cpp)
    target_link_libraries(history_tests PRIVATE arena_sim)
    add_test(NAME history COMMAND history_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(resume_tests tests/resume_test.cpp src/arena/Save.cpp)
    target_link_libraries(resume_tests PRIVATE arena_sim)
    add_test(NAME resume COMMAND resume_tests "${CMAKE_SOURCE_DIR}/data")
    add_executable(escorts_tests tests/escorts_test.cpp)
    target_link_libraries(escorts_tests PRIVATE arena_sim)
    add_test(NAME escorts COMMAND escorts_tests "${CMAKE_SOURCE_DIR}/data")
    add_test(NAME arena_ui COMMAND Kingdom --smoke)
    set_tests_properties(arena_ui PROPERTIES TIMEOUT 240)
    if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
        add_test(NAME repository COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/repository.ps1")
        set_tests_properties(repository PROPERTIES ENVIRONMENT "GIT_CONFIG_COUNT=0")
    endif()
endif()
