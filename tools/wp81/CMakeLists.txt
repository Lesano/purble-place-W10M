# Windows Phone 8.1 (ARM) build: one pple-view.exe with SDL2, SDL2_image, SDL2_ttf and the C/C++
# runtime linked in.  See README.md for why it is put together this way.  Use build-wp81-arm.ps1;
# it enters the Visual Studio 2017 ARM environment and passes the paths below.
cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)  # CMAKE_MSVC_RUNTIME_LIBRARY, not /MD in the default flags
# The compiler checks must not link: only the import libraries made below suit this target.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(pple-wp81 LANGUAGES C CXX)

set(_tools "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(PPLE_SDL2_SRC "${_tools}/third_party/SDL2-src" CACHE PATH "SDL2 2.0.14 source tree")
set(PPLE_SDL2_IMAGE_SRC "${_tools}/third_party/SDL2_image-src" CACHE PATH "SDL2_image source tree")
set(PPLE_SDL2_TTF_SRC "${_tools}/third_party/SDL2_ttf-src" CACHE PATH "SDL2_ttf source tree")
set(PPLE_WINMD_DIR "" CACHE PATH "UnionMetadata directory holding the full Windows.winmd")
set(PPLE_PHONE_WINMD "" CACHE FILEPATH "Windows.Phone.PhoneContract.winmd")
set(PPLE_PLATFORM_WINMD_DIR "" CACHE PATH "Directory holding platform.winmd")
set(PPLE_VCCORLIB "" CACHE FILEPATH "The ARM store vccorlib.lib (its static half is used)")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "")  # given per target: /ZW refuses /MT
# CMake would otherwise link the desktop kernel32/user32/gdi32 set into the app.
set(CMAKE_C_STANDARD_LIBRARIES "")
set(CMAKE_CXX_STANDARD_LIBRARIES "")

add_compile_definitions(
  WINAPI_FAMILY=WINAPI_FAMILY_PHONE_APP _WIN32_WINNT=0x0603 WINVER=0x0603 NTDDI_VERSION=0x06030000
  _ARM_WINAPI_PARTITION_DESKTOP_SDK_AVAILABLE=1 UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)

# --- import libraries: only what Windows Phone 8.1 exports ---
file(GLOB _defs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/implibs/*.def")
set(_implibs)
foreach(_def IN LISTS _defs)
  get_filename_component(_name "${_def}" NAME_WLE)
  set(_lib "${CMAKE_CURRENT_BINARY_DIR}/implibs/${_name}.lib")
  add_custom_command(OUTPUT "${_lib}"
    COMMAND "${CMAKE_AR}" /nologo /machine:arm "/def:${_def}" "/out:${_lib}"
    DEPENDS "${_def}" VERBATIM)
  list(APPEND _implibs "${_lib}")
endforeach()
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/implibs")

# --- SDL2, from its own Windows Phone 8.1 project's file list ---
file(READ "${PPLE_SDL2_SRC}/VisualC-WinRT/WinPhone81_VS2013/SDL-WinPhone81.vcxproj" _vcxproj)
string(REGEX MATCHALL "<ClCompile Include=\"[^\"]+\"" _entries "${_vcxproj}")
set(_sdl_c)
set(_sdl_cx)
foreach(_entry IN LISTS _entries)
  string(REGEX REPLACE "^<ClCompile Include=\"(.*)\"$" "\\1" _file "${_entry}")
  string(REPLACE "\\" "/" _file "${_file}")
  string(REPLACE "../../" "${PPLE_SDL2_SRC}/" _file "${_file}")
  # Every .cpp except the plain Win32 power query is C++/CX.
  if(_file MATCHES "\\.cpp$" AND NOT _file MATCHES "SDL_syspower")
    list(APPEND _sdl_cx "${_file}")
  else()
    list(APPEND _sdl_c "${_file}")
  endif()
endforeach()

# SDL's one use of ppltasks links the whole ConcRT scheduler, which needs APIs the phone lacks, to
# finish a suspend on another thread.  Do that short work in the handler itself instead.
set(_app_src "${PPLE_SDL2_SRC}/src/core/winrt/SDL_winrtapp_direct3d.cpp")
file(READ "${_app_src}" _app)
string(REPLACE "\r\n" "\n" _app "${_app}")
set(_app_before "${_app}")
string(REPLACE "#include \"ppltasks.h\"\nusing namespace concurrency;\n" "" _app "${_app}")
string(REPLACE "    create_task([this, deferral]()\n    {" "    {" _app "${_app}")
string(REPLACE "        deferral->Complete();\n    });" "        deferral->Complete();\n    }" _app "${_app}")
if(_app MATCHES "create_task|ppltasks|Complete\\(\\);\n    }\\)" OR _app STREQUAL _app_before)
  message(FATAL_ERROR "SDL_winrtapp_direct3d.cpp is not the SDL 2.0.14 source this patch expects")
endif()
set(_app_out "${CMAKE_CURRENT_BINARY_DIR}/patched/src/core/winrt/SDL_winrtapp_direct3d.cpp")
file(CONFIGURE OUTPUT "${_app_out}" CONTENT "@_app@" @ONLY)
list(REMOVE_ITEM _sdl_cx "${_app_src}")
list(APPEND _sdl_cx "${_app_out}")
# Its relative includes ("../../SDL_internal.h") resolve from the original directory.
set_source_files_properties("${_app_out}" PROPERTIES
  INCLUDE_DIRECTORIES "${PPLE_SDL2_SRC}/src/core/winrt")

# SDL 2.0.14 turns a clip rectangle by 90 degrees with its height where its width belongs, so in
# landscape everything past x + height is cut off.
set(_d3d_src "${PPLE_SDL2_SRC}/src/render/direct3d11/SDL_render_d3d11.c")
file(READ "${_d3d_src}" _d3d)
string(REPLACE "outRect->bottom = sdlRect->x + sdlRect->h;" "outRect->bottom = sdlRect->x + sdlRect->w;"
       _d3d_fixed "${_d3d}")
if(_d3d_fixed STREQUAL _d3d)
  message(FATAL_ERROR "SDL_render_d3d11.c is not the SDL 2.0.14 source this patch expects")
endif()
set(_d3d_out "${CMAKE_CURRENT_BINARY_DIR}/patched/src/render/direct3d11/SDL_render_d3d11.c")
file(CONFIGURE OUTPUT "${_d3d_out}" CONTENT "@_d3d_fixed@" @ONLY)
list(REMOVE_ITEM _sdl_c "${_d3d_src}")
list(APPEND _sdl_c "${_d3d_out}")
set_source_files_properties("${_d3d_out}" PROPERTIES
  INCLUDE_DIRECTORIES "${PPLE_SDL2_SRC}/src/render/direct3d11")

file(COPY "${PPLE_SDL2_SRC}/include/" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/sdl2-headers/SDL2"
     FILES_MATCHING PATTERN "*.h")
add_library(pple_sdl2 INTERFACE)
target_include_directories(pple_sdl2 INTERFACE "${CMAKE_CURRENT_BINARY_DIR}/sdl2-headers"
                                               "${CMAKE_CURRENT_BINARY_DIR}/sdl2-headers/SDL2")

add_library(sdl2_c STATIC ${_sdl_c})
target_compile_options(sdl2_c PRIVATE /MT /w)
target_include_directories(sdl2_c PRIVATE "${PPLE_SDL2_SRC}/include" "${PPLE_SDL2_SRC}/src")

# The C++/CX half.  The compiler only accepts /ZW with /MD; undefining _DLL afterwards makes the
# runtime headers declare the static runtime, which is the one linked.  The metadata is Windows
# 10's (this compiler cannot read the 8.1 one): WinRT interfaces never change once shipped, and
# the 8.1 version macros above keep SDL to the calls 8.1 has.
add_library(sdl2_cx OBJECT ${_sdl_cx} wp81_shell.cpp)
set_target_properties(sdl2_cx PROPERTIES CXX_STANDARD 14)
target_compile_options(sdl2_cx PRIVATE /MD /U_DLL /EHsc /w /ZW "/AI${PPLE_WINMD_DIR}"
  "/AI${PPLE_PLATFORM_WINMD_DIR}" "/FU${PPLE_PHONE_WINMD}")
target_include_directories(sdl2_cx PRIVATE "${PPLE_SDL2_SRC}/include" "${PPLE_SDL2_SRC}/src")

# --- SDL2_image, SDL2_ttf and the game's own libraries ---
add_subdirectory("${_tools}/sdl2-static" sdl2-static)
foreach(_lib pple_zlib pple_png pple_jpeg pple_freetype pple_sdl2_image pple_sdl2_ttf)
  target_compile_options(${_lib} PRIVATE /MT)
endforeach()
set(PPLE_BUILD_HOST_VIEW OFF CACHE BOOL "" FORCE)
set(PPLE_USE_MEDIA_FOUNDATION OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory("${_tools}/pple-res" pple-res EXCLUDE_FROM_ALL)
target_compile_options(pple_core PRIVATE /MT /EHsc)
target_compile_options(pple_audio PRIVATE /MT /EHsc)

# --- the app ---
set(_res "${_tools}/pple-res")
list(TRANSFORM PPLE_VIEW_SOURCES PREPEND "${_res}/")
add_executable(pple-view WIN32 ${PPLE_VIEW_SOURCES}
  "${_res}/src/viewer/sdl2_compat.cpp"
  "${_res}/src/viewer/wp81/phone_args.cpp"
  "${_res}/src/viewer/wp81/phone_main.cpp"
  "${_res}/src/viewer/wp81/SDL2-WinRTResources.rc"
  wp81_stubs.c ${_implibs} $<TARGET_OBJECTS:sdl2_cx>)
set_source_files_properties(${_implibs} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
target_compile_definitions(pple-view PRIVATE PPLE_USE_SDL2=1 PPLE_WP81=1 PPLE_HAVE_SDL_TTF=1
  PPLE_HAVE_SDL_IMAGE=1 PPLE_HAVE_SDL2_IMAGE=1)
option(PPLE_TOUCH_TEST "Show window and touch coordinates over the game" OFF)
if(PPLE_TOUCH_TEST)
  target_compile_definitions(pple-view PRIVATE PPLE_TOUCH_TEST=1)
endif()
target_compile_options(pple-view PRIVATE $<$<COMPILE_LANGUAGE:C>:/MT> $<$<COMPILE_LANGUAGE:CXX>:/MT /EHsc>)
target_include_directories(pple-view PRIVATE "${_res}/include" "${_res}/src/viewer/wp81")
target_link_libraries(pple-view PRIVATE pple_core pple_audio pple_sdl2_image pple_sdl2_ttf sdl2_c
  pple_sdl2 "${PPLE_VCCORLIB}" libcmt.lib libvcruntime.lib libucrt.lib libcpmt.lib
  uuid.lib d3d11.lib dxgi.lib)
target_link_options(pple-view PRIVATE /MACHINE:ARM /APPCONTAINER /SUBSYSTEM:WINDOWS,6.03 /MAP
  /INCREMENTAL:NO /OPT:REF
  /NODEFAULTLIB:msvcrt.lib /NODEFAULTLIB:msvcprt.lib /NODEFAULTLIB:vccorlib.lib
  /NODEFAULTLIB:kernel32.lib /NODEFAULTLIB:runtimeobject.lib /NODEFAULTLIB:windowsapp.lib /NODEFAULTLIB:ole32.lib /NODEFAULTLIB:mmdevapi.lib
  # Resolve these from vccorlib120_app before vccorlib.lib offers the 2015 runtime's.
  "/INCLUDE:?InitializeData@Details@Platform@@YAJH@Z"
  "/INCLUDE:?UninitializeData@Details@Platform@@YAXH@Z"
  "/INCLUDE:?GetIidsFn@@YAJHPAKPBU__s_GUID@@PAPAVGuid@Platform@@@Z"
  "/INCLUDE:?GetActivationFactoryByPCWSTR@@YAJPAXAAVGuid@Platform@@PAPAX@Z")
