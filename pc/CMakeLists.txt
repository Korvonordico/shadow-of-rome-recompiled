# Shadow of Rome con PS2Recomp: prova di fattibilita'.
# Collega il codice tradotto da ps2_recomp (SOR_GENERATED_DIR) al runtime di
# PS2Recomp (SOR_PS2RECOMP). Si costruisce da WSL, vedi pc/compila_pc.sh.
cmake_minimum_required(VERSION 3.24)
project(ShadowOfRomeRecomp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Copia di PS2Recomp (e5636981) dentro il progetto, con le nostre correzioni
# (elenco in pc/patch/README.md; differenze con "git diff" nella copia).
set(SOR_PS2RECOMP "${CMAKE_CURRENT_SOURCE_DIR}/../ps2recomp" CACHE PATH "Checkout di PS2Recomp")
set(SOR_GENERATED_DIR "$ENV{HOME}/sor/gen/main" CACHE PATH "Uscita di ps2_recomp")
set(SOR_GENERATED_OPT "-O1" CACHE STRING "Ottimizzazione del codice tradotto")

set(PS2X_BUILD_RECOMP OFF)
set(PS2X_BUILD_ANALYZER OFF)
set(PS2X_BUILD_TEST OFF)
set(PS2X_BUILD_STUDIO OFF)
set(PS2X_BUILD_RUNTIME ON)
# ON: ImGui and rlImGui are fetched and the engine panel (ps2_debug_panel.cpp) is built into sor.exe; it starts only
# with SOR_DEBUG_PANEL=1 (the launcher's hidden DEBUG page). OFF: no panel, as before 9/11.
set(PS2X_ENABLE_DEBUG_UI ON CACHE BOOL "" FORCE)
set(SOR_FFMPEG_DIR "$ENV{HOME}/sor/ff/install" CACHE PATH "FFmpeg statico fatto da pc/compila_ffmpeg.sh")
set(PS2X_ENABLE_FFMPEG ON CACHE BOOL "" FORCE)
set(PS2X_ENABLE_SCCACHE OFF CACHE BOOL "" FORCE)
set(PS2X_ENABLE_AGRESSIVE_LOGS OFF CACHE BOOL "" FORCE)

# raylib with its own settings (config.h, read by raylib's CMake) except two: its F12 screenshot and Ctrl+F12 GIF
# (screenshot000.png in the game folder, black when the video card draws). F12 is our photo key (sor_foto.cpp).
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(SUPPORT_SCREEN_CAPTURE OFF CACHE BOOL "" FORCE)
set(SUPPORT_GIF_RECORDING OFF CACHE BOOL "" FORCE)

add_subdirectory("${SOR_PS2RECOMP}" "${CMAKE_BINARY_DIR}/ps2recomp" EXCLUDE_FROM_ALL)
# Come rogue-galaxy-recomp: con clang su MinGW l'LTO del runtime rompe il TLS.
set_property(TARGET ps2_runtime PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE OFF)
# Le stesse istruzioni del codice tradotto (SSE4.1): le usa la via veloce di VU1 e del disegno.
target_compile_options(ps2_runtime PRIVATE -march=x86-64-v2)

file(GLOB sor_sources CONFIGURE_DEPENDS "${SOR_GENERATED_DIR}/*.cpp")
list(LENGTH sor_sources sor_count)
message(STATUS "codice tradotto: ${sor_count} file")
add_library(sor_generated STATIC ${sor_sources})
target_include_directories(sor_generated BEFORE PRIVATE "${SOR_GENERATED_DIR}")
target_link_libraries(sor_generated PRIVATE ps2_runtime)
# -march=x86-64-v2: il codice tradotto usa istruzioni SSE4.1 e SSSE3 (MMI e VU0 della PS2).
target_compile_options(sor_generated PRIVATE ${SOR_GENERATED_OPT} -march=x86-64-v2 -g0 -fno-strict-aliasing -fwrapv
    -Wno-unused-label -Wno-unused-variable -Wno-unused-but-set-variable)
set_target_properties(sor_generated PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
target_precompile_headers(sor_generated PRIVATE
    <ps2_runtime_macros.h> <ps2_runtime.h>
    <ps2_recompiled_functions.h> <ps2_recompiled_stubs.h>
    <ps2_syscalls.h> <ps2_stubs.h>)
# La tabella delle funzioni (23 MB, un solo costruttore) senza ottimizzare.
set_source_files_properties("${SOR_GENERATED_DIR}/register_functions.cpp" PROPERTIES
    SKIP_UNITY_BUILD_INCLUSION ON SKIP_PRECOMPILE_HEADERS ON COMPILE_OPTIONS "-O0")

# SoundTouch 2.4.1 (Olli Parviainen, LGPL-2.1: pc/soundtouch/COPYING.TXT), the time stretcher PCSX2 uses too, copied
# unchanged from PCSX2's 3rdparty/soundtouch and built with PCSX2's settings. The smooth audio (sor_audio.cpp) plays
# the sound through it.
file(GLOB soundtouch_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/soundtouch/source/SoundTouch/*.cpp")
add_library(soundtouch STATIC ${soundtouch_sources})
target_include_directories(soundtouch PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/soundtouch/soundtouch")
target_compile_definitions(soundtouch PUBLIC SOUNDTOUCH_FLOAT_SAMPLES ST_NO_EXCEPTION_HANDLING)
set_target_properties(soundtouch PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_compile_options(soundtouch PRIVATE -O3 -ffast-math)

add_executable(sor "${CMAKE_CURRENT_SOURCE_DIR}/main_sor.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/sor_hle.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/sor_profilo.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/sor_prove.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_tasti.cpp"    # the keyboard and controller mapping (launcher: CONTROLS > KEYBOARD / CONTROLLER), read by ps2_pad.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_foto.cpp"     # the photo key (F12): the photos folder
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_inizio.cpp"   # the start screen in the game window (test: start-screen.on)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_settings.cpp" # the start screen's SETTINGS page
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_azioni.cpp"   # SETTINGS > OPTIONS: UPDATES and REPORT A PROBLEM (windows.h)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_disco.cpp"    # the disc chosen at START when the game starts with no launcher (windows.h)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_mods.cpp"     # MODS: MODS FOLDER and CUSTOM KIT (raylib's PNG, no windows.h)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_vibra.cpp"    # the controller's vibration through XInput (launcher: CONTROLS > VIBRATION)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_mouse_raw.cpp" # the mouse movement read as it arrives (raw input, own thread)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_mouse.cpp"    # mouse look (launcher: CONTROLS > MOUSE LOOK), the pointer, the picture after Alt+Tab
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_film_hd.cpp"  # HD replacement films from the mods folder (a mod: no film is shipped)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_trucchi.cpp"  # debug cheats, only with SOR_CHEATS (the launcher's hidden DEBUG page)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_salvarapido.cpp" # debug quick save F5/F4, only with quicksave.on
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_attori.cpp"   # debug actor list F10 -> attori.txt (always on, only reads memory)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_camera.cpp"   # debug free camera, only with SOR_FREECAM=1 (same page)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_vignetta.cpp"   # screen veil off, only with SOR_NO_VIGNETTE=1 (GRAPHICS page, VIGNETTE)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_vu1.cpp"        # SOR_VU1: PCSX2's microVU from sor-vu.dll (loaded at run time), or both VU1s compared
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_audio.cpp"      # smooth audio through SoundTouch (OPTIONS page, SMOOTH AUDIO; SOR_AUDIO_STRETCH=0 = off)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_texturetag.cpp" # texture tags: who draws each texture (only with MODS > SAVE TEXTURES)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_oim.cpp"        # the European disc's pictures replaced from mods\oim (PNG)
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_upscale.cpp"    # the HUD sheet made sharp on the player's PC
    "${CMAKE_CURRENT_SOURCE_DIR}/sor_fogli.cpp"      # our words on the pictures read from the player's disc
    "${CMAKE_CURRENT_SOURCE_DIR}/sor.rc")            # the manifest (sor.manifest): UTF-8 paths, for game folders with any letters
# The black box (Iris Insight: a picture and a short report when the game freezes, crashes or slows down) is
# built only into my local test builds: its licence is not the GPL, so it is not in this repository. Without
# it, or with -DSOR_NO_BLACKBOX=ON (the published package), sor_blackbox_off.cpp stands in and does nothing.
option(SOR_NO_BLACKBOX "Build without the black box, as the published package" OFF)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/blackbox/blackbox.cpp" AND NOT SOR_NO_BLACKBOX)
    target_sources(sor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/sor_blackbox.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/blackbox/blackbox.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/sor_scheletro.cpp") # skeleton rules (sor-cattivo), with the sentinel switch
    target_include_directories(sor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
else()
    target_sources(sor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/sor_blackbox_off.cpp")
endif()
# ffmpeg: headers and libraries for sor_film_hd.cpp. user32/gdi32 come from the toolchain's defaults and raylib: named
# here they would come before raylib, and Windows' CloseWindow would win over raylib's (lld warns "duplicate symbol").
target_link_libraries(sor PRIVATE sor_generated ps2_runtime ffmpeg soundtouch comdlg32 bcrypt ole32 uuid) # comdlg32: the window to choose a file; ole32 and uuid: the one to choose a folder (OPTIONS > SAVES)
# Engine panel (F12, only with SOR_DEBUG_PANEL=1): PS2Recomp's "Runtime Debugger", ImGui drawn with raylib.
if(PS2X_ENABLE_DEBUG_UI AND TARGET rlImGui)
    target_sources(sor PRIVATE "${SOR_PS2RECOMP}/ps2xRuntime/src/lib/ps2_debug_panel.cpp")
    target_link_libraries(sor PRIVATE rlImGui imgui)
    target_compile_definitions(sor PRIVATE PS2X_ENABLE_DEBUG_UI=1)
endif()
# The American disc (SLUS_209.02; pc/compila_usa.sh builds it in its own folder from its own translation): the port's
# code takes the American addresses (SA() in pc/sor_indirizzi.h, table pc/sor_indirizzi_usa.h made by
# strumenti/rimappa_usa.py) and the program is sor-usa.exe. OFF: the European sor.exe, as before.
option(SOR_REGION_USA "Build sor-usa.exe for the American executable SLUS_209.02" OFF)
set(SOR_EXE_NAME sor)
if(SOR_REGION_USA)
    set(SOR_EXE_NAME sor-usa)
    target_compile_definitions(sor PRIVATE SOR_REGION_USA=1)
    set_target_properties(sor PROPERTIES OUTPUT_NAME sor-usa)
endif()
# Keyboards that do not answer made the start 40 seconds long: sor_joystick.c gives GLFW the controllers without asking them.
target_sources(sor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/sor_joystick.c")
set(SOR_GLFW "${CMAKE_BINARY_DIR}/_deps/raylib-src/src/external/glfw")
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/sor_joystick.c" PROPERTIES
    INCLUDE_DIRECTORIES "${SOR_GLFW}/include;${SOR_GLFW}/src" COMPILE_DEFINITIONS "UNICODE;_UNICODE;WINVER=0x0501;_GLFW_WIN32")
target_link_options(sor PRIVATE -static -Wl,--allow-multiple-definition -Wl,-Map=${SOR_EXE_NAME}.map)
