# q3: OpenArena's game code (qagame) + psDooM, on libpsd
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Build the fetched+patched tree:   tools/psdev build q3
#
# No engine patch: the stock ioquake3 engine loads this native qagame from
# the "psdoom" mod directory (vm_game 0), with OpenArena 0.8.8's data.
# psdoom-q3 (from psdoom-q3.sh) starts it.
cmake_minimum_required(VERSION 3.16)
project(psdoom-q3 VERSION 0.2.0 LANGUAGES C)

set(Q3_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/code)
if(NOT EXISTS ${Q3_SRC}/game/g_main.c)
    message(FATAL_ERROR "no upstream tree in ${Q3_SRC}: run tools/psdev fetch q3")
endif()

set(PSD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../libpsd ${CMAKE_BINARY_DIR}/libpsd)

# ioquake3's ARCH_STRING, which the engine appends to the module name
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" Q3_PROC)
if(Q3_PROC MATCHES "^(x86_64|amd64)$")
    set(Q3_ARCH x86_64)
elseif(Q3_PROC MATCHES "^i.86$")
    set(Q3_ARCH x86)
elseif(Q3_PROC MATCHES "^(aarch64|arm64)$")
    set(Q3_ARCH arm64)
else()
    set(Q3_ARCH ${Q3_PROC})
endif()

# the Makefile's Q3GOBJ (baseq3 qagame)
set(Q3_GAME g_main ai_chat ai_cmd ai_dmnet ai_dmq3 ai_main ai_team ai_vcmd
    bg_misc bg_lib bg_pmove bg_slidemove g_active g_arenas g_admin g_bot g_client
    g_cmds g_cmds_ext g_combat g_items bg_alloc g_fileops g_killspree g_misc
    g_missile g_mover g_playerstore g_session g_spawn g_svcmds g_svcmds_ext
    g_target g_team g_trigger g_unlagged g_utils g_vote g_weapon g_syscalls)
list(TRANSFORM Q3_GAME PREPEND ${Q3_SRC}/game/)
list(TRANSFORM Q3_GAME APPEND .c)

add_library(qagame MODULE ${Q3_GAME}
    ${Q3_SRC}/qcommon/q_math.c
    ${Q3_SRC}/qcommon/q_shared.c
    psdoom/g_psd.c)
target_include_directories(qagame PRIVATE ${Q3_SRC}/game psdoom)
target_compile_definitions(qagame PRIVATE QAGAME)
target_link_libraries(qagame PRIVATE psd m)
set_target_properties(qagame PROPERTIES
    PREFIX "" OUTPUT_NAME qagame${Q3_ARCH}
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/psdoom
    C_STANDARD 99 C_EXTENSIONS ON)
# 2014 code: tentative definitions in headers, and warnings that newer
# compilers make errors
target_compile_options(qagame PRIVATE -fno-strict-aliasing -fcommon
    -Wno-unused -Wno-pointer-sign -Wno-parentheses -Wno-missing-braces
    -Wno-format-truncation -Wno-format-overflow -Wno-stringop-truncation
    -Wno-unknown-warning-option)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(qagame PRIVATE -Wno-unused-but-set-variable
        -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types
        -Wno-error=int-conversion)
endif()

# OpenArena's client game and menus as native modules, for clients whose
# data has no usable QVMs (Debian's OpenArena paks ship stubs): the Haiku
# client that tools/psdev builds (engines/ioq3) loads them with vm_cgame 0
# and vm_ui 0. Unchanged OpenArena code, no libpsd.
if(HAIKU)
    set(PSQ3_CLIENT_MODULES_DEFAULT ON)
else()
    set(PSQ3_CLIENT_MODULES_DEFAULT OFF)
endif()
option(PSQ3_CLIENT_MODULES "Build OpenArena's cgame and ui as native modules"
    ${PSQ3_CLIENT_MODULES_DEFAULT})

set(Q3_BG ${Q3_SRC}/game/bg_misc.c ${Q3_SRC}/game/bg_lib.c
    ${Q3_SRC}/qcommon/q_math.c ${Q3_SRC}/qcommon/q_shared.c)

if(PSQ3_CLIENT_MODULES)
    # the Makefile's Q3CGOBJ_ and Q3UIOBJ_ (baseq3 cgame and q3_ui)
    set(Q3_CGAME cg_main cg_challenges cg_consolecmds cg_draw cg_drawtools
        cg_effects cg_ents cg_event cg_info cg_localents cg_marks cg_players
        cg_playerstate cg_predict cg_scoreboard cg_servercmds cg_snapshot
        cg_unlagged cg_view cg_weapons cg_syscalls)
    list(TRANSFORM Q3_CGAME PREPEND ${Q3_SRC}/cgame/)
    list(TRANSFORM Q3_CGAME APPEND .c)
    add_library(cgame MODULE ${Q3_CGAME} ${Q3_BG}
        ${Q3_SRC}/game/bg_pmove.c ${Q3_SRC}/game/bg_slidemove.c)
    target_compile_definitions(cgame PRIVATE CGAME)

    set(Q3_UI main addbots atoms cdkey challenges cinematics confirm connect
        controls2 credits demo2 display firstconnect gameinfo ingame loadconfig
        menu mfield mods network options password playermodel players
        playersettings preferences qmenu removebots saveconfig serverinfo
        servers2 setup sound sparena specifyserver splevel sppostgame spskill
        startserver team teamorders video votemenu votemenu_fraglimit
        votemenu_timelimit votemenu_gametype votemenu_kick votemenu_map
        votemenu_custom)
    list(TRANSFORM Q3_UI PREPEND ${Q3_SRC}/q3_ui/ui_)
    list(TRANSFORM Q3_UI APPEND .c)
    add_library(ui MODULE ${Q3_UI} ${Q3_BG} ${Q3_SRC}/ui/ui_syscalls.c)
    target_compile_definitions(ui PRIVATE UI)

    foreach(m cgame ui)
        target_link_libraries(${m} PRIVATE m)
        set_target_properties(${m} PROPERTIES
            PREFIX "" OUTPUT_NAME ${m}${Q3_ARCH}
            LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/psdoom
            C_STANDARD 99 C_EXTENSIONS ON)
        target_compile_options(${m} PRIVATE -fno-strict-aliasing -fcommon
            -Wno-unused -Wno-pointer-sign -Wno-parentheses -Wno-missing-braces
            -Wno-format-truncation -Wno-format-overflow -Wno-stringop-truncation
            -Wno-unknown-warning-option)
        if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${m} PRIVATE -Wno-unused-but-set-variable
                -Wno-error=implicit-function-declaration
                -Wno-error=incompatible-pointer-types -Wno-error=int-conversion)
        endif()
    endforeach()
    set(PSQ3_CLIENT_TARGETS cgame ui)
    install(TARGETS cgame ui LIBRARY DESTINATION lib/psdoom-plus/q3/psdoom)
endif()

# the launcher, next to the mod directory; only once the module has linked,
# so a missing build/q3/psdoom-q3 means a failed build
add_custom_target(psdoom-q3 ALL
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/psdoom-q3.sh
            ${CMAKE_BINARY_DIR}/psdoom-q3
    COMMAND chmod 755 ${CMAKE_BINARY_DIR}/psdoom-q3
    DEPENDS qagame ${PSQ3_CLIENT_TARGETS} psdoom-q3.sh)

install(TARGETS qagame LIBRARY DESTINATION lib/psdoom-plus/q3/psdoom)
install(PROGRAMS psdoom-q3.sh DESTINATION bin RENAME psdoom-q3)
