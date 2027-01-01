cmake_minimum_required(VERSION 3.24)
project(testdrive_enhanced C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(TDE_STATIC_SDL "Link SDL3 into the game executable" ${WIN32})
if(TDE_STATIC_SDL)
    find_package(SDL3 QUIET CONFIG COMPONENTS SDL3-static)
    if(NOT SDL3_FOUND OR NOT TARGET SDL3::SDL3-static)
        message(FATAL_ERROR
            "Static SDL3 is required. Set SDL3_DIR to the directory containing SDL3Config.cmake "
            "for a static SDK, or configure with -DTDE_STATIC_SDL=OFF to use the SDK default.")
    endif()
    set(TDE_SDL_TARGET SDL3::SDL3-static)
else()
    find_package(SDL3 REQUIRED CONFIG)
    set(TDE_SDL_TARGET SDL3::SDL3)
endif()

file(GLOB_RECURSE TD_SOURCES CONFIGURE_DEPENDS src/*.c)
file(GLOB_RECURSE TD_ENHANCED_SOURCES CONFIGURE_DEPENDS src/enhanced/*.c)
# The Amiga engine (src/amiga, the --amiga features): its globals are renamed by a force-included header so that
# they do not clash with the DOS game's functions of the same names.
file(GLOB_RECURSE TD_AMIGA_SOURCES CONFIGURE_DEPENDS src/amiga/*.c)

add_executable(testdrive-enhanced ${TD_SOURCES})
target_include_directories(testdrive-enhanced PRIVATE src)
target_link_libraries(testdrive-enhanced PRIVATE ${TDE_SDL_TARGET})

# Native Windows only. All original shader inputs live outside the repository.
# No asset fetch occurs at configure, build or game startup.
set(TDE_CRT_ASSETS "" CACHE PATH "Directory prepared with tools/prepare_crt.py")
option(TDE_CRT "Embed the four Retro Crisis DOS Flat presets" OFF)
if(TDE_CRT)
    if(NOT WIN32 OR CMAKE_CROSSCOMPILING OR NOT IS_DIRECTORY "${TDE_CRT_ASSETS}/shaders_slang")
        message(FATAL_ERROR "TDE_CRT requires a native Windows build and a prepared TDE_CRT_ASSETS directory")
    endif()
    if(SDL3_VERSION VERSION_LESS 3.4.0)
        message(FATAL_ERROR "TDE_CRT requires SDL 3.4 or newer for PNG lookup textures")
    endif()
    find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
    find_program(TDE_GLSLANG NAMES glslang glslangValidator REQUIRED)
    find_program(TDE_SPIRV_CROSS NAMES spirv-cross REQUIRED)
    add_executable(tde_crt_compile tools/crt_compile.c)
    set_target_properties(tde_crt_compile PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/shader-tools")
    target_link_libraries(tde_crt_compile PRIVATE d3dcompiler dxguid)
    if(MINGW)
        target_link_options(tde_crt_compile PRIVATE -municode)
    endif()
    set(crt_header "${CMAKE_CURRENT_BINARY_DIR}/generated/crt_data.h")
    file(GLOB_RECURSE crt_inputs CONFIGURE_DEPENDS "${TDE_CRT_ASSETS}/shaders_slang/*")
    add_custom_command(OUTPUT "${crt_header}"
        COMMAND Python3::Interpreter -I -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/crt_pack.py"
            --compiler $<TARGET_FILE:tde_crt_compile> --glslang "${TDE_GLSLANG}"
            --cross "${TDE_SPIRV_CROSS}" --assets "${TDE_CRT_ASSETS}" --output "${crt_header}"
        DEPENDS tde_crt_compile tools/crt_pack.py tools/prepare_crt.py
            "${TDE_GLSLANG}" "${TDE_SPIRV_CROSS}" ${crt_inputs}
        VERBATIM)
    target_sources(testdrive-enhanced PRIVATE "${crt_header}")
    target_include_directories(testdrive-enhanced PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_compile_definitions(testdrive-enhanced PRIVATE TDE_CRT)
endif()
if(MINGW)
    # Keep compiler debug records out of the shipped game, as in the launcher.
    target_link_options(testdrive-enhanced PRIVATE $<$<CONFIG:Release>:-s>)
endif()

if(MSVC)
    target_compile_options(testdrive-enhanced PRIVATE /W3)
    set_source_files_properties(${TD_AMIGA_SOURCES} PROPERTIES COMPILE_OPTIONS
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/src/amiga/anames.h")
else()
    # The memory model reads multi-byte values through byte pointers (see src/mem.h).
    target_compile_options(testdrive-enhanced PRIVATE -Wall -Wextra -Wno-unused-parameter -fno-strict-aliasing)
    # The renderer does per-pixel work every frame; keep it optimised in Debug builds.
    set_source_files_properties(${TD_ENHANCED_SOURCES} PROPERTIES COMPILE_OPTIONS -O2)
    # The Amiga engine composes its screens and mixes Paula's four channels every frame: optimised too.
    set_source_files_properties(${TD_AMIGA_SOURCES} PROPERTIES COMPILE_OPTIONS
        "-include;${CMAKE_CURRENT_SOURCE_DIR}/src/amiga/anames.h;-O2")
endif()

get_target_property(TDE_SDL_TYPE ${TDE_SDL_TARGET} TYPE)
if(WIN32 AND TDE_SDL_TYPE STREQUAL "SHARED_LIBRARY")
    add_custom_command(TARGET testdrive-enhanced POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:testdrive-enhanced> $<TARGET_FILE_DIR:testdrive-enhanced>
        COMMAND_EXPAND_LISTS)
endif()

# The game's launcher ("Test Drive Enhanced"): the version (PC or Amiga), the game folders, the options and the
# Amiga features; built beside testdrive-enhanced.exe. It needs wxWidgets 3.2 (MSYS2:
# mingw-w64-x86_64-wxwidgets3.2-msw) and a C++17 compiler.
option(TDE_LAUNCHER "Also build the launcher, Test Drive Enhanced.exe (wxWidgets)" ON)
if(TDE_LAUNCHER)
    # a wxWidgets package config (MSYS2, wxWidgets' own builds) or wx-config (distributions); launcher/ finds it
    find_package(wxWidgets 3.2 CONFIG QUIET COMPONENTS core base)
    find_program(TDE_WX_CONFIG NAMES wx-config wx-config-3.2)
    if(wxWidgets_FOUND OR TDE_WX_CONFIG)
        add_subdirectory(launcher)
        if(TDE_CRT)
            target_compile_definitions(tdelauncher PRIVATE TDE_CRT)
        endif()
    else()
        message(STATUS "wxWidgets 3.2 not found: the launcher is not built (-DTDE_LAUNCHER=OFF hides this)")
    endif()
endif()
