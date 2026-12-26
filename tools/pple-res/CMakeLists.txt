cmake_minimum_required(VERSION 3.20)
project(pple-res LANGUAGES CXX)

# C++20 is the desktop default. For VS 2017 (v141), especially UWP/ARM32 targets, configure with
# -DCMAKE_CXX_STANDARD=17.
set(CMAKE_CXX_STANDARD 20 CACHE STRING "C++ standard (use 17 for VS 2017 v141 / Windows 10 Mobile UWP)")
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
# For Windows 10 Mobile / UWP, prefer the WAV pack path (--audio-dir) instead of
# Media Foundation: generate it on desktop with `pple-res audio-pack`.
# ---------------------------------------------------------------------------
set(PPLE_AUDIO_TARGET "")
set(_pple_mf_default OFF)
if(WIN32 AND NOT EMSCRIPTEN AND NOT "${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore")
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
# Viewer: Windows 10 Mobile / UWP ARM32 only (SDL2).
# The native host build is for the pple-res WAV-pack utility; it does not build
# a desktop game viewer. SDL3 is not used by this fork.
# ---------------------------------------------------------------------------
set(PPLE_SDL2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2-uwp-arm"
    CACHE PATH "SDL2 development tree for UWP ARM32")
set(PPLE_SDL2_IMAGE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2_image-uwp-arm"
    CACHE PATH "SDL2_image development tree for UWP ARM32")
set(PPLE_SDL2_TTF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2_ttf-uwp-arm"
    CACHE PATH "SDL2_ttf development tree for UWP ARM32")
option(PPLE_BUILD_VIEW "Build the Windows 10 Mobile viewer" ON)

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

if(PPLE_BUILD_VIEW AND "${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore")
  set(_pple_sdl_header "${PPLE_SDL2_ROOT}/include/SDL2/SDL.h")
  if(EXISTS "${_pple_sdl_header}")
    add_executable(pple-view ${PPLE_VIEW_SOURCES})
    set(_pple_uwp_entry "${CMAKE_CURRENT_SOURCE_DIR}/src/viewer/uwp")
    set_target_properties(pple-view PROPERTIES WIN32_EXECUTABLE TRUE)
    target_sources(pple-view PRIVATE
      src/viewer/sdl2_compat.cpp
      "${_pple_uwp_entry}/uwp_args.cpp"
      "${_pple_uwp_entry}/uwp_winrt_main.cpp"
      "${_pple_uwp_entry}/SDL2-WinRTResources.rc")
    target_compile_definitions(pple-view PRIVATE
      PPLE_USE_SDL2=1
      __WINRT__=1
    )
    target_include_directories(pple-view PRIVATE 
						 "${CMAKE_CURRENT_SOURCE_DIR}/include"
						 "${PPLE_SDL2_ROOT}/include"
                                                 "${PPLE_SDL2_ROOT}/include/SDL2"
                                                 "${_pple_uwp_entry}")
    target_link_directories(pple-view PRIVATE "${PPLE_SDL2_ROOT}/lib")
    target_link_libraries(pple-view PRIVATE SDL2)
    if(NOT EXISTS "${PPLE_SDL2_IMAGE_ROOT}/include/SDL2/SDL_image.h")
      message(FATAL_ERROR "Missing SDL2_image UWP ARM32 headers under ${PPLE_SDL2_IMAGE_ROOT}")
    endif()
    target_include_directories(pple-view PRIVATE "${PPLE_SDL2_IMAGE_ROOT}/include"
                                                 "${PPLE_SDL2_IMAGE_ROOT}/include/SDL2")
    target_link_directories(pple-view PRIVATE "${PPLE_SDL2_IMAGE_ROOT}/lib")
    target_link_libraries(pple-view PRIVATE SDL2_image)
    target_compile_definitions(pple-view PRIVATE PPLE_HAVE_SDL_IMAGE=1 PPLE_HAVE_SDL2_IMAGE=1)

    if(NOT EXISTS "${PPLE_SDL2_TTF_ROOT}/include/SDL2/SDL_ttf.h")
      message(FATAL_ERROR "Missing SDL2_ttf UWP ARM32 headers under ${PPLE_SDL2_TTF_ROOT}")
    endif()
    target_include_directories(pple-view PRIVATE "${PPLE_SDL2_TTF_ROOT}/include"
                                                 "${PPLE_SDL2_TTF_ROOT}/include/SDL2")
    target_link_directories(pple-view PRIVATE "${PPLE_SDL2_TTF_ROOT}/lib")
    target_link_libraries(pple-view PRIVATE
      pple_core
      ${PPLE_AUDIO_TARGET}
      SDL2
      SDL2_image
      SDL2_ttf
      WindowsApp
    )
    target_compile_definitions(pple-view PRIVATE PPLE_HAVE_SDL_TTF=1)
    message(STATUS "pple-view: enabled (Windows 10 Mobile UWP ARM32)")
  else()
    message(FATAL_ERROR "Missing UWP SDL2 headers: ${_pple_sdl_header}")
  endif()
elseif(PPLE_BUILD_VIEW)
  message(STATUS "pple-view: skipped (this fork only builds the WindowsStore ARM32 app)")
endif()
