cmake_minimum_required(VERSION 3.20)
project(pple-res LANGUAGES CXX)

# C++20 is the desktop default. For VS 2017 (v141) configure with -DCMAKE_CXX_STANDARD=17.
set(CMAKE_CXX_STANDARD 20 CACHE STRING "C++ standard (use 17 for VS 2017 v141)")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# ---------------------------------------------------------------------------
# Core: PE resources, CAB/MSZIP, DEFLATE, PNG, SHA-256.  Standard library only.
# ---------------------------------------------------------------------------
add_library(pple_core STATIC
  src/pe_image.cpp
  src/cab.cpp
  src/inflate.cpp
  src/png.cpp
  src/png_write.cpp
  src/xml.cpp
  src/scene.cpp
  src/movie.cpp
  src/concentration.cpp
  src/cakes.cpp
  src/shop.cpp
  src/animation.cpp
  src/mui.cpp
  src/split_list.cpp
  src/rgmh.cpp
  src/sha256.cpp
)
target_include_directories(pple_core PUBLIC include)

include(CTest)
if(BUILD_TESTING)
  add_executable(pple-concentration-test tests/concentration_test.cpp)
  target_link_libraries(pple-concentration-test PRIVATE pple_core)
  add_test(NAME concentration-eye-reward COMMAND pple-concentration-test)
  add_executable(pple-cakes-test tests/cakes_test.cpp)
  target_link_libraries(pple-cakes-test PRIVATE pple_core)
  add_test(NAME cakes-model-and-widget COMMAND pple-cakes-test)
  add_executable(pple-cakes-clock-test tests/cakes_clock_test.cpp)
  target_link_libraries(pple-cakes-clock-test PRIVATE pple_core)
  add_test(NAME cakes-conveyor-clock COMMAND pple-cakes-clock-test)
  add_executable(pple-animation-test tests/animation_test.cpp)
  target_link_libraries(pple-animation-test PRIVATE pple_core)
  add_test(NAME resource-animation-timeline COMMAND pple-animation-test)
  add_executable(pple-shop-test tests/shop_test.cpp)
  target_link_libraries(pple-shop-test PRIVATE pple_core)
  add_test(NAME shop-rules COMMAND pple-shop-test)
endif()

if(MSVC)
  target_compile_options(pple_core PRIVATE /W4 /permissive-)
else()
  target_compile_options(pple_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Audio: WMA decoding through Media Foundation.  Kept out of pple_core so that
# library stays dependency-free.  The WAV writer is portable and lives in
# wav.cpp; wma.cpp is the Windows desktop decoder, wma_stub.cpp the web/portable
# stand-in, so every target links the same interface either way.
#
# The phone uses the WAV pack path (--audio-dir) instead of Media Foundation: generate it on desktop with `pple-res audio-pack`.
# ---------------------------------------------------------------------------
set(PPLE_AUDIO_TARGET "")
set(_pple_mf_default OFF)
if(WIN32 AND NOT EMSCRIPTEN)
  set(_pple_mf_default ON)
endif()
option(PPLE_USE_MEDIA_FOUNDATION "Decode shipped WMA through Windows Media Foundation (desktop)" ${_pple_mf_default})
if(PPLE_USE_MEDIA_FOUNDATION)
  add_library(pple_audio STATIC src/wma.cpp src/wav.cpp)
  target_include_directories(pple_audio PUBLIC include)
  target_link_libraries(pple_audio PUBLIC mfplat mfuuid mfreadwrite ole32)
  set(PPLE_AUDIO_TARGET pple_audio)
  message(STATUS "pple_audio: enabled (Media Foundation)")
else()
  add_library(pple_audio STATIC src/wma_stub.cpp src/wav.cpp)
  target_include_directories(pple_audio PUBLIC include)
  set(PPLE_AUDIO_TARGET pple_audio)
  message(STATUS "pple_audio: built without Media Foundation (use --audio-dir WAV pack for sound)")
endif()
if(PPLE_AUDIO_TARGET AND NOT MSVC)
  target_compile_options(pple_audio PRIVATE -Wall -Wextra -Wpedantic)
elseif(PPLE_AUDIO_TARGET)
  target_compile_options(pple_audio PRIVATE /W4 /permissive-)
endif()
# ---------------------------------------------------------------------------
# CLI: pple-res
# ---------------------------------------------------------------------------
add_executable(pple-res src/main.cpp)
target_link_libraries(pple-res PRIVATE pple_core ${PPLE_AUDIO_TARGET})

# ---------------------------------------------------------------------------
# XML data-model inventory: pple-xml
# ---------------------------------------------------------------------------
add_executable(pple-xml src/schema_main.cpp)
target_link_libraries(pple-xml PRIVATE pple_core)

foreach(tool pple-res pple-xml)
  if(MSVC)
    target_compile_options(${tool} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${tool} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endforeach()

# ---------------------------------------------------------------------------
# Viewer.  The phone app is built by tools/wp81 from the source list below; this
# project can only build the same viewer for a PC, to test it without a phone.
# ---------------------------------------------------------------------------
option(PPLE_BUILD_HOST_VIEW "Build the viewer for this PC, to test the phone code path" OFF)

set(PPLE_VIEW_SOURCES
  src/view_main.cpp
  src/viewer/app.cpp
  src/viewer/audio.cpp
  src/viewer/browser.cpp
  src/viewer/cakes_screen.cpp
  src/viewer/shop_screen.cpp
  src/viewer/cakes_chef.cpp
  src/viewer/cakes_tools.cpp
  src/viewer/cakes_transport.cpp
  src/viewer/cakes_clock.cpp
  src/viewer/cakes_play.cpp
  src/viewer/card_assets.cpp
  src/viewer/hud.cpp
  src/viewer/input.cpp
  src/viewer/level_art.cpp
  src/viewer/loop.cpp
  src/viewer/menu.cpp
  src/viewer/movie.cpp
  src/viewer/pair_hud.cpp
  src/viewer/pairs_effects.cpp
  src/viewer/pairs_render.cpp
  src/viewer/pairs_round.cpp
  src/viewer/pairs_setup.cpp
  src/viewer/pairs_state.cpp
  src/viewer/professor.cpp
  src/viewer/resources.cpp
  src/viewer/scene.cpp
  src/viewer/textures.cpp
  src/viewer/tips.cpp
  src/viewer/overlays.cpp
)

get_directory_property(_pple_parent PARENT_DIRECTORY)
if(_pple_parent)
  set(PPLE_VIEW_SOURCES ${PPLE_VIEW_SOURCES} PARENT_SCOPE)  # tools/wp81 builds the same sources
endif()

if(PPLE_BUILD_HOST_VIEW)
  # The PC test viewer: the same sources and the same SDL2 compatibility layer as the phone app,
  # so graphics and sound can be checked with --shot/--script-click without a device.
  set(PPLE_SDL2_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2-src"
      CACHE PATH "SDL2 source tree")
  set(PPLE_SDL2_IMAGE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2_image-src"
      CACHE PATH "SDL2_image source tree")
  set(PPLE_SDL2_TTF_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2_ttf-src"
      CACHE PATH "SDL2_ttf source tree")
  enable_language(C)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")  # SDL2.dll beside pple-view.exe
  set(SDL_STATIC OFF CACHE BOOL "" FORCE)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  add_subdirectory("${PPLE_SDL2_SRC}" sdl2 EXCLUDE_FROM_ALL)
  add_library(pple_sdl2 INTERFACE)
  target_link_libraries(pple_sdl2 INTERFACE SDL2)
  file(COPY "${PPLE_SDL2_SRC}/include/" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/sdl2-headers/SDL2"
       FILES_MATCHING PATTERN "*.h")
  target_include_directories(pple_sdl2 INTERFACE "${CMAKE_CURRENT_BINARY_DIR}/sdl2-headers"
                                                 "${CMAKE_CURRENT_BINARY_DIR}/sdl2-headers/SDL2")
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../sdl2-static" sdl2-static)
  add_executable(pple-view ${PPLE_VIEW_SOURCES} src/viewer/sdl2_compat.cpp)
  target_compile_definitions(pple-view PRIVATE PPLE_USE_SDL2=1 PPLE_HOST_VIEW=1 PPLE_HAVE_SDL_TTF=1
                                               PPLE_HAVE_SDL_IMAGE=1 PPLE_HAVE_SDL2_IMAGE=1)
  target_link_libraries(pple-view PRIVATE pple_core ${PPLE_AUDIO_TARGET} pple_sdl2_image
                                          pple_sdl2_ttf pple_sdl2)
  if(BUILD_TESTING)
    add_executable(pple-mixer-test tests/mixer_test.cpp src/viewer/sdl2_compat.cpp)
    target_compile_definitions(pple-mixer-test PRIVATE PPLE_HOST_VIEW=1 PPLE_HAVE_SDL2_IMAGE=1)
    target_link_libraries(pple-mixer-test PRIVATE pple_sdl2_image pple_sdl2_ttf pple_sdl2)
    add_test(NAME viewer-audio-mixer COMMAND pple-mixer-test)
  endif()
  message(STATUS "pple-view: enabled (PC test viewer, SDL2)")
endif()
