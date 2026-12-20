cmake_minimum_required(VERSION 3.24)
project(tuxracer-modern VERSION 0.1.9 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(TUXRACER_WARNINGS "Enable useful compiler warnings" ON)
option(TUXRACER_WINDOWS_CONSOLE "Keep a console window attached to the game on Windows (useful for debugging)" OFF)
option(TUXRACER_MODS "Compile the mods/ overlay (see docs/MODDING.md)" ON)

find_package(OpenGL REQUIRED)
find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2_mixer REQUIRED CONFIG)

# Only the Tcl core is needed - the game never uses Tk. Stock FindTCL demands
# Tk as well, which fails on MSYS2 and in cross-builds (see cmake/FindTclCore.cmake).
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
find_package(TclCore REQUIRED)

configure_file(cmake/config.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/config.h @ONLY)
file(GLOB TUXRACER_C_SOURCES CONFIGURE_DEPENDS src/*.c)
file(GLOB TUXRACER_CXX_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(tuxracer ${TUXRACER_C_SOURCES} ${TUXRACER_CXX_SOURCES})

target_compile_definitions(tuxracer PRIVATE HAVE_CONFIG_H=1)
target_include_directories(tuxracer PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/generated
    ${TCL_INCLUDE_PATH}
)

# --- mod overlay ------------------------------------------------------------
# Everything under mods/ is our own code and is kept separate from src/.
# mods/mods.c (the registry) is always compiled, because the hook calls in
# src/main.c and src/loop.c link against it; with TUXRACER_MODS=OFF it simply
# has no mods to dispatch to, which makes every hook a cheap no-op.
if(TUXRACER_MODS)
    file(GLOB TUXRACER_MOD_SOURCES CONFIGURE_DEPENDS mods/*.c)
    target_compile_definitions(tuxracer PRIVATE TUXRACER_MODS_ENABLED=1)
    message(STATUS "Tux Racer mods: ON - ${TUXRACER_MOD_SOURCES}")
else()
    set(TUXRACER_MOD_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/mods/mods.c")
    message(STATUS "Tux Racer mods: OFF - hooks present but no mods compiled in")
endif()
target_sources(tuxracer PRIVATE ${TUXRACER_MOD_SOURCES})
target_include_directories(tuxracer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/mods)

target_link_libraries(tuxracer PRIVATE
    OpenGL::GL
    TuxRacer::TclCore
    SDL2::SDL2
    SDL2_mixer::SDL2_mixer
)

if(WIN32)
    # A distinct executable name and Windows version metadata make this build
    # identifiable without changing the checked-in original executable.
    enable_language(RC)
    target_sources(tuxracer PRIVATE cmake/tuxracer-win.rc)
    set_target_properties(tuxracer PROPERTIES OUTPUT_NAME TuxRacerWin)
    # Root launcher starts the real game beside the bundled runtime DLLs.
    add_executable(tuxracer_launcher WIN32 windows/launcher.c cmake/tuxracer-win.rc)
    set_target_properties(tuxracer_launcher PROPERTIES OUTPUT_NAME TuxRacerWin
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/launcher")
endif()

if(APPLE)
    target_compile_definitions(tuxracer PRIVATE GL_SILENCE_DEPRECATION=1)
    target_link_libraries(tuxracer PRIVATE OpenGL::GLU SDL2::SDL2main)
elseif(WIN32)
    target_link_libraries(tuxracer PRIVATE OpenGL::GLU)
    # SDL2 redirects main() to SDL_main on Windows; SDL2main provides the
    # real WinMain/console entry point.
    target_link_libraries(tuxracer PRIVATE SDL2::SDL2main)
    if(NOT TUXRACER_WINDOWS_CONSOLE)
        set_target_properties(tuxracer PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
else()
    target_link_libraries(tuxracer PRIVATE OpenGL::GLU m)
endif()

if(TUXRACER_WARNINGS)
    if(MSVC)
        target_compile_options(tuxracer PRIVATE /W3)
    else()
        target_compile_options(tuxracer PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations)
    endif()
endif()

# Prefer an explicitly supplied data tree, then a standalone engine/data tree,
# then the repository's shared data. All platforms use the same assets.
set(TUXRACER_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data" CACHE PATH "Game data directory")
if(NOT EXISTS "${TUXRACER_DATA_DIR}/tuxracer_init.tcl" AND
   EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../data/tuxracer_init.tcl")
    set(TUXRACER_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../data")
endif()
if(NOT EXISTS "${TUXRACER_DATA_DIR}/tuxracer_init.tcl")
    message(FATAL_ERROR "Game data not found: ${TUXRACER_DATA_DIR}")
endif()
add_custom_command(TARGET tuxracer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${TUXRACER_DATA_DIR}"
            "$<TARGET_FILE_DIR:tuxracer>/data")

# Focused regression tests run in the Windows comparison build, without a GUI.
option(TUXRACER_BUILD_TESTS "Build focused race and save regression tests" OFF)
if(TUXRACER_BUILD_TESTS)
    set(TEST_COMMON_SOURCES ${TUXRACER_C_SOURCES} ${TUXRACER_CXX_SOURCES})
    list(REMOVE_ITEM TEST_COMMON_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c")
    set(RACE_TEST_SOURCES ${TEST_COMMON_SOURCES})
    list(REMOVE_ITEM RACE_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/course_mgr.c")
    set(PROGRESS_TEST_SOURCES ${TEST_COMMON_SOURCES})
    list(REMOVE_ITEM PROGRESS_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/race_select.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/course_mgr.c")
    set(MENU_TEST_SOURCES ${TEST_COMMON_SOURCES})
    list(REMOVE_ITEM MENU_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/menu_background.c")
    set(SAVE_TEST_SOURCES ${TEST_COMMON_SOURCES})
    list(REMOVE_ITEM SAVE_TEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/save.c")
    add_executable(race_score_test tests/race_score_test.c ${RACE_TEST_SOURCES} mods/mods.c)
    add_executable(save_roundtrip_test tests/save_roundtrip_test.c ${SAVE_TEST_SOURCES} mods/mods.c)
    add_executable(bunny_runtime_test tests/bunny_runtime_test.c ${TEST_COMMON_SOURCES} mods/mods.c)
    add_executable(options_config_test tests/options_config_test.c ${TEST_COMMON_SOURCES} mods/mods.c)
    add_executable(tournament_progress_test tests/tournament_progress_test.c ${PROGRESS_TEST_SOURCES} mods/mods.c)
    add_executable(menu_background_state_test tests/menu_background_state_test.c ${MENU_TEST_SOURCES} mods/mods.c)
    add_executable(menu_audio_integration_test tests/menu_audio_integration_test.c ${TEST_COMMON_SOURCES} mods/mods.c)
    foreach(test_target race_score_test save_roundtrip_test bunny_runtime_test options_config_test tournament_progress_test menu_background_state_test menu_audio_integration_test)
        target_compile_definitions(${test_target} PRIVATE HAVE_CONFIG_H=1)
        target_include_directories(${test_target} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated ${TCL_INCLUDE_PATH} src mods)
        target_link_libraries(${test_target} PRIVATE TuxRacer::TclCore SDL2::SDL2 SDL2_mixer::SDL2_mixer OpenGL::GL OpenGL::GLU)
        if(NOT WIN32 AND NOT APPLE)
            target_link_libraries(${test_target} PRIVATE m)
        endif()
    endforeach()

    # This test needs Mesa plus Xvfb, available in the Linux CI runner. It
    # draws the production fish_model.c into an SDL OpenGL compatibility
    # context without launching a race or depending on game state.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(fish_model_gl_test tests/fish_model_gl_test.c src/fish_model.c)
        target_compile_definitions(fish_model_gl_test PRIVATE HAVE_CONFIG_H=1)
        target_include_directories(fish_model_gl_test PRIVATE
            ${CMAKE_CURRENT_BINARY_DIR}/generated ${TCL_INCLUDE_PATH} src)
        target_link_libraries(fish_model_gl_test PRIVATE SDL2::SDL2 OpenGL::GL OpenGL::GLU m)
        if(TUXRACER_WARNINGS)
            target_compile_options(fish_model_gl_test PRIVATE
                -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations)
        endif()
    endif()
endif()
