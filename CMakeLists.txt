# Pepperland NX: The Beatles: Rock Band (Xbox 360) for Nintendo Switch.
#
# Cross build only: devkitA64 + libnx, with cmake/switch-rexglue-gcc.cmake as the toolchain file.
# The code generator (rexglue codegen config/tbrb_manifest.toml) runs on the PC first; this build
# only compiles the generated/default/ it left, which is the translation of your own default.xex
# and must never be published.
cmake_minimum_required(VERSION 3.25)
project(tbrb LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REXSDK_DIR "" CACHE PATH "Patched ReXGlue SDK tree (v0.10.0 + the project8-sw series)")
if(NOT EXISTS "${REXSDK_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Set REXSDK_DIR to the patched SDK tree")
endif()
set(TBRB_GENERATED_DIR "${CMAKE_SOURCE_DIR}/generated/default" CACHE PATH
    "Code translated locally from your own disc's default.xex")
if(NOT EXISTS "${TBRB_GENERATED_DIR}/sources.cmake" OR
   NOT EXISTS "${TBRB_GENERATED_DIR}/tbrb_pch.h" OR
   NOT EXISTS "${TBRB_GENERATED_DIR}/tbrb_init.h")
    message(FATAL_ERROR "generated/default/ is incomplete: run the code generator on the PC first")
endif()

add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
include("${TBRB_GENERATED_DIR}/sources.cmake")
if(NOT GENERATED_SOURCES)
    message(FATAL_ERROR "generated/default/sources.cmake lists no translation unit")
endif()

add_library(tbrb_recomp OBJECT ${GENERATED_SOURCES})
target_include_directories(tbrb_recomp PRIVATE
    "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src" "${TBRB_GENERATED_DIR}")
target_link_libraries(tbrb_recomp PRIVATE rex::runtime)
target_precompile_headers(tbrb_recomp PRIVATE "${TBRB_GENERATED_DIR}/tbrb_pch.h")
# From project8-sw: GCC merged pairs of 64-bit copies of the guest context into one 128-bit q
# register load/store, and a page fault in between came back with the register zeroed on Horizon.
target_compile_options(tbrb_recomp PRIVATE -fno-tree-slp-vectorize -fno-tree-vectorize)
set(TBRB_RECOMP_OPT "-O2" CACHE STRING "Optimization level of the translated code")
target_compile_options(tbrb_recomp PRIVATE ${TBRB_RECOMP_OPT})

add_executable(tbrb
    src/main.cpp
    src/tbrb_net.cpp
    src/tbrb_input.cpp
    src/tbrb_gpu_wait.cpp
    src/tbrb_locale.cpp
    src/hx_data.cpp
    src/tbrb_menu_patch.cpp
    src/tbrb_settings_menu.cpp
    src/tbrb_rumble.cpp
    src/tbrb_update.cpp
    src/tbrb_update_core.cpp
    src/tbrb_spin.cpp
    src/tbrb_audio_threads.cpp
    src/tbrb_world_rate.cpp
    src/tbrb_job_barrier.cpp
    src/tbrb_shader_dialog.cpp
    src/tbrb_diag.cpp
    src/tbrb_dlc.cpp
    src/tbrb_chart.cpp
    src/tbrb_song_chart.cpp
    src/tbrb_debug_menu.cpp
    src/tbrb_theater.cpp
    src/tbrb_discord.cpp
    src/tbrb_mic.cpp
    src/tbrb_usb_instruments.cpp
    src/tbrb_perf.cpp
    src/tbrb_cores.cpp
    src/native/tbrb_native_system.cpp
    src/native/native_renderer.cpp
    src/native/native_textures.cpp
    src/native/native_geometry_shaders.cpp)
target_include_directories(tbrb PRIVATE
    "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src" "${TBRB_GENERATED_DIR}"
    "${REXSDK_DIR}/thirdparty/imgui"
    "${REXSDK_DIR}/src/graphics"
    "${REXSDK_DIR}/src/ui/shaders/vulkan_spirv"
    "${REXSDK_DIR}/thirdparty/glslang")
target_compile_definitions(tbrb PRIVATE TBRB_NATIVE_RENDERER=1)
target_link_libraries(tbrb PRIVATE tbrb_recomp xxhash)
# zlib: the game's scene files are deflate blocks (src/hx_data.cpp, one picture of the vocals intro).
find_package(ZLIB REQUIRED)
target_link_libraries(tbrb PRIVATE ZLIB::ZLIB)
if(TARGET SPIRV-Tools-opt)
    target_link_libraries(tbrb PRIVATE SPIRV-Tools-opt SPIRV-Tools-link SPIRV-Tools)
endif()
# src/tbrb_input.cpp wraps these SDK imports (instrument subtype, serialized input).
target_link_options(tbrb PRIVATE
    "LINKER:--wrap=__imp__XamInputGetCapabilities"
    "LINKER:--wrap=__imp__XamInputGetState"
    "LINKER:--wrap=__imp__XamInputSetState"
    # src/tbrb_net.cpp replaces these three (offline receive loop, random user ids).
    "LINKER:--wrap=__imp__NetDll_WSARecvFrom"
    "LINKER:--wrap=__imp__NetDll_WSAGetOverlappedResult"
    "LINKER:--wrap=__imp__NetDll_XNetRandom"
    # src/tbrb_diag.cpp logs file opens and counts the game's frames.
    "LINKER:--wrap=__imp__NtCreateFile"
    "LINKER:--wrap=__imp__NtOpenFile"
    "LINKER:--wrap=__imp__NtReadFile"
    "LINKER:--wrap=__imp__VdSwap")

# The version: the VERSION file, the only place it is set (the release tools read it too).
file(READ "${CMAKE_SOURCE_DIR}/VERSION" TBRB_VERSION)
string(STRIP "${TBRB_VERSION}" TBRB_VERSION)
# Only main.cpp logs it, so a new version doesn't rebuild the translated code.
set_property(SOURCE src/main.cpp src/tbrb_update.cpp APPEND PROPERTY COMPILE_DEFINITIONS TBRB_VERSION_STRING="${TBRB_VERSION}")
if(NOT REXGLUE_PLATFORM_SWITCH)
    # PC test build (Linux): the same port with the same native renderer, run on the developer's
    # machine with a software Vulkan driver, scripted input and frame captures. Not a release.
    rexglue_configure_target(tbrb GPU_PLUGINS xenos)
    target_compile_definitions(tbrb PRIVATE TBRB_PC_TEST=1
        TBRB_IMGUI_FONT_DIR="${REXSDK_DIR}/thirdparty/imgui/misc/fonts")
    # The Switch's libnx limits, for PC runs with TBRB_TEST_SWITCH_LIMITS=1 (pthread_detach).
    target_sources(tbrb PRIVATE src/tbrb_pc_switch_limits.cpp)
    target_link_libraries(tbrb PRIVATE ${CMAKE_DL_LIBS})
    # src/tbrb_update.cpp on a computer: AES and SHA for its tests (the Switch uses libnx's).
    find_package(OpenSSL REQUIRED COMPONENTS Crypto)
    target_link_libraries(tbrb PRIVATE OpenSSL::Crypto)
    # src/tbrb_net.cpp, PC test only: a trace of the network thread's waits.
    target_link_options(tbrb PRIVATE "LINKER:--wrap=__imp__NetDll_WSAWaitForMultipleEvents"
        "LINKER:--wrap=__imp__NetDll_WSASetEvent" "LINKER:--wrap=__imp__NetDll_WSAResetEvent")
    # The native renderer is built on the Xenos plugin's shader translator and texture code, which
    # the Switch build links in whole. Here the plugin stays the shared library the SDK loads, with
    # its symbols visible so the executable can link against the same copy.
    set_target_properties(rexgpu-xenos PROPERTIES
        CXX_VISIBILITY_PRESET default VISIBILITY_INLINES_HIDDEN OFF)
    target_link_libraries(tbrb PRIVATE rex::runtime rexgpu-xenos)
    target_include_directories(tbrb PRIVATE
        $<TARGET_PROPERTY:imgui,INTERFACE_INCLUDE_DIRECTORIES>
        "${REXSDK_DIR}/thirdparty/renderdoc")
    return()
endif()
rexglue_switch_configure_target(tbrb GPU_PLUGINS xenos)
# src/tbrb_cores.cpp: every core mask the program sets goes through it (four cores: core 3 kept for
# the port's background threads, out of the game's masks).
target_link_options(tbrb PRIVATE "LINKER:--wrap=svcSetThreadCoreMask")
# The name shown in the Switch's homebrew menu and its author: the only place they are set. Change
# them here or at configure time (cmake -DTBRB_APP_NAME="..." -DTBRB_APP_AUTHOR="..."). Nothing on
# the SD card depends on them: settings, saves, logs and shader caches live next to the .nro,
# wherever that folder is and whatever it is called, and their file names come from the game's
# title ID, not from the application's name.
set(TBRB_APP_NAME "Pepperland NX (The Beatles: Rock Band)" CACHE STRING "Name in the homebrew menu")
set(TBRB_APP_AUTHOR "SantiBros" CACHE STRING "Author in the homebrew menu")
# The icon (256x256 baseline JPEG, at most 128 KiB): switch/icons/sunburst.jpg or flower.jpg, drawn
# by tools/art/make_icons.py, or any other file (cmake -DTBRB_ICON=/path/to/icon.jpg). The installer
# page lets each player choose too.
set(TBRB_ICON "${CMAKE_SOURCE_DIR}/switch/icons/sunburst.jpg" CACHE FILEPATH "Icon of the .nro")
rexglue_switch_add_nro(tbrb NAME "${TBRB_APP_NAME}" AUTHOR "${TBRB_APP_AUTHOR}"
    VERSION "${TBRB_VERSION}" ICON "${TBRB_ICON}")
# The .nro is packed after linking: a new icon relinks, so it is packed again.
set_property(TARGET tbrb APPEND PROPERTY LINK_DEPENDS "${TBRB_ICON}")
