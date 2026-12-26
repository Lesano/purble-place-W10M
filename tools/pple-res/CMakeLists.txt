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
# Viewer: pple-view (SDL3 on desktop, SDL2 on Windows 10 Mobile / UWP ARM32).
# Skipped automatically when the platform's SDL headers are not present.
# ---------------------------------------------------------------------------
# third_party/ sits next to this project, not inside it.
set(PPLE_SDL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL3-3.4.10/x86_64-w64-mingw32"
    CACHE PATH "SDL3 development tree (contains include/SDL3, lib, bin)")
set(PPLE_SDL_IMAGE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL3_image-3.4.6/x86_64-w64-mingw32"
    CACHE PATH "SDL3_image development tree")
set(PPLE_SDL_TTF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL3_ttf-3.2.2/x86_64-w64-mingw32"
    CACHE PATH "SDL3_ttf development tree")
# SDL3 explicitly rejects Windows RT/UWP, so WindowsStore uses UWP-built SDL2 ports.
set(PPLE_SDL2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2-uwp-arm"
    CACHE PATH "SDL2 development tree for UWP ARM32")
set(PPLE_SDL2_IMAGE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2_image-uwp-arm"
    CACHE PATH "SDL2_image development tree for UWP ARM32")
set(PPLE_SDL2_TTF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/SDL2_ttf-uwp-arm"
    CACHE PATH "SDL2_ttf development tree for UWP ARM32")
option(PPLE_BUILD_VIEW "Build the SDL resource viewer" ON)

# One source list, two targets: the desktop/UWP viewer below and the browser build at the end of
# this file.  They share every module; only the platform libraries differ.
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

if(PPLE_BUILD_VIEW AND NOT EMSCRIPTEN)
  if("${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore")
    set(_pple_sdl_header "${PPLE_SDL2_ROOT}/include/SDL2/SDL.h")
  else()
    set(_pple_sdl_header "${PPLE_SDL_ROOT}/include/SDL3/SDL.h")
  endif()
  if(EXISTS "${_pple_sdl_header}")
    add_executable(pple-view ${PPLE_VIEW_SOURCES})
    if(WIN32 AND NOT "${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore")
      # Normal play is a GUI application; CLI tools remain console applications.
      # Windows 10 Mobile / UWP uses a different app model and packaging; keep the
      # desktop WinMain/bootstrap out of that target.
      set_target_properties(pple-view PROPERTIES WIN32_EXECUTABLE TRUE)
      target_sources(pple-view PRIVATE src/viewer/windows_entry.cpp)
    endif()
    target_link_libraries(pple-view PRIVATE pple_core ${PPLE_AUDIO_TARGET})

    if("${CMAKE_SYSTEM_NAME}" STREQUAL "WindowsStore")
      # UWP ARM32: SDL2 + the SDL3 compatibility layer, plus the non-XAML
      # WinRT CoreApplication entry (WinMain -> SDL_WinRTRunApp) and the blank
      # cursor resource SDL2's WinRT backend expects.
      set(_pple_uwp_entry "${CMAKE_CURRENT_SOURCE_DIR}/src/viewer/uwp")
      set_target_properties(pple-view PROPERTIES WIN32_EXECUTABLE TRUE)
      target_sources(pple-view PRIVATE
        src/viewer/sdl2_compat.cpp
        "${_pple_uwp_entry}/uwp_args.cpp"
        "${_pple_uwp_entry}/uwp_winrt_main.cpp"
        "${_pple_uwp_entry}/SDL2-WinRTResources.rc")
      target_compile_definitions(pple-view PRIVATE PPLE_USE_SDL2=1)
      # SDL2_ttf/SDL2_image headers use #include "SDL.h", so the SDL2 header
      # directory itself must be on the include path in addition to its parent.
      # The uwp dir is also the .rc file's cursor-resource search path.
      target_include_directories(pple-view PRIVATE "${PPLE_SDL2_ROOT}/include"
                                                   "${PPLE_SDL2_ROOT}/include/SDL2"
                                                   "${_pple_uwp_entry}")
      target_link_directories(pple-view PRIVATE "${PPLE_SDL2_ROOT}/lib")
      target_link_libraries(pple-view PRIVATE SDL2)
      if(EXISTS "${PPLE_SDL2_IMAGE_ROOT}/include/SDL2/SDL_image.h")
        target_include_directories(pple-view PRIVATE "${PPLE_SDL2_IMAGE_ROOT}/include"
                                                     "${PPLE_SDL2_IMAGE_ROOT}/include/SDL2")
        target_link_directories(pple-view PRIVATE "${PPLE_SDL2_IMAGE_ROOT}/lib")
        target_link_libraries(pple-view PRIVATE SDL2_image)
        target_compile_definitions(pple-view PRIVATE PPLE_HAVE_SDL_IMAGE=1 PPLE_HAVE_SDL2_IMAGE=1)
      endif()
      if(EXISTS "${PPLE_SDL2_TTF_ROOT}/include/SDL2/SDL_ttf.h")
        target_include_directories(pple-view PRIVATE "${PPLE_SDL2_TTF_ROOT}/include")
        target_link_directories(pple-view PRIVATE "${PPLE_SDL2_TTF_ROOT}/lib")
        target_link_libraries(pple-view PRIVATE SDL2_ttf)
        target_compile_definitions(pple-view PRIVATE PPLE_HAVE_SDL_TTF=1)
      endif()
      message(STATUS "pple-view: enabled (UWP SDL2) at ${PPLE_SDL2_ROOT}")
    else()
      target_include_directories(pple-view PRIVATE "${PPLE_SDL_ROOT}/include")
      target_link_directories(pple-view PRIVATE "${PPLE_SDL_ROOT}/lib")
      target_link_libraries(pple-view PRIVATE SDL3)

      # Optional extras: JPEG decoding and the HUD font.
      if(EXISTS "${PPLE_SDL_IMAGE_ROOT}/include/SDL3_image/SDL_image.h")
        target_include_directories(pple-view PRIVATE "${PPLE_SDL_IMAGE_ROOT}/include")
        target_link_directories(pple-view PRIVATE "${PPLE_SDL_IMAGE_ROOT}/lib")
        target_link_libraries(pple-view PRIVATE SDL3_image)
        target_compile_definitions(pple-view PRIVATE PPLE_HAVE_SDL_IMAGE=1)
      endif()
      if(EXISTS "${PPLE_SDL_TTF_ROOT}/include/SDL3_ttf/SDL_ttf.h")
        target_include_directories(pple-view PRIVATE "${PPLE_SDL_TTF_ROOT}/include")
        target_link_directories(pple-view PRIVATE "${PPLE_SDL_TTF_ROOT}/lib")
        target_link_libraries(pple-view PRIVATE SDL3_ttf)
        target_compile_definitions(pple-view PRIVATE PPLE_HAVE_SDL_TTF=1)
      endif()

      # Ship the matching runtimes next to the executable (desktop packaging only).
      foreach(runtime "${PPLE_SDL_ROOT}/bin/SDL3.dll"
                      "${PPLE_SDL_IMAGE_ROOT}/bin/SDL3_image.dll"
                      "${PPLE_SDL_TTF_ROOT}/bin/SDL3_ttf.dll")
        if(EXISTS "${runtime}")
          add_custom_command(TARGET pple-view POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${runtime}"
                    "$<TARGET_FILE_DIR:pple-view>"
            VERBATIM)
        endif()
      endforeach()
      message(STATUS "pple-view: enabled (desktop SDL3) at ${PPLE_SDL_ROOT}")
    endif()

    if(MSVC)
      target_compile_options(pple-view PRIVATE /W4 /permissive-)
    else()
      target_compile_options(pple-view PRIVATE -Wall -Wextra -Wpedantic)
    endif()
  else()
    message(STATUS "pple-view: disabled, no SDL headers under ${_pple_sdl_header}")
  endif()
endif()

# Windows 10 Mobile is the only packaged viewer target in this fork.
