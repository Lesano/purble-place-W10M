# SDL2_image and SDL2_ttf (with jpeg, png, zlib and freetype) as static libraries, built from
# the upstream source trees.  The Windows Phone 8.1 app links them into pple-view.exe; the PC
# test viewer uses the same build.
#
# Included with add_subdirectory() after PPLE_SDL2_IMAGE_SRC and PPLE_SDL2_TTF_SRC are set and
# after an SDL2 target named pple_sdl2 exists (it supplies the SDL headers).
enable_language(C)

set(_jpeg "${PPLE_SDL2_IMAGE_SRC}/external/jpeg-9b")
set(_png "${PPLE_SDL2_IMAGE_SRC}/external/libpng-1.6.37")
set(_zlib "${PPLE_SDL2_IMAGE_SRC}/external/zlib-1.2.11")
set(_ft "${PPLE_SDL2_TTF_SRC}/external/freetype-2.9.1")
foreach(_dir IN ITEMS "${_jpeg}" "${_png}" "${_zlib}" "${_ft}")
  if(NOT EXISTS "${_dir}")
    message(FATAL_ERROR "Missing dependency source tree: ${_dir}")
  endif()
endforeach()

# --- zlib ---
set(_zlib_src adler32 compress crc32 deflate infback inffast inflate inftrees trees uncompr zutil)
list(TRANSFORM _zlib_src PREPEND "${_zlib}/")
list(TRANSFORM _zlib_src APPEND ".c")
add_library(pple_zlib STATIC ${_zlib_src})
target_include_directories(pple_zlib PUBLIC "${_zlib}")

# --- libpng ---
file(COPY "${_png}/scripts/pnglibconf.h.prebuilt" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/png")
file(RENAME "${CMAKE_CURRENT_BINARY_DIR}/png/pnglibconf.h.prebuilt"
            "${CMAKE_CURRENT_BINARY_DIR}/png/pnglibconf.h")
set(_png_src png pngerror pngget pngmem pngpread pngread pngrio pngrtran pngrutil pngset pngtrans
             pngwio pngwrite pngwtran pngwutil)
list(TRANSFORM _png_src PREPEND "${_png}/")
list(TRANSFORM _png_src APPEND ".c")
add_library(pple_png STATIC ${_png_src})
target_include_directories(pple_png PUBLIC "${_png}" "${CMAKE_CURRENT_BINARY_DIR}/png")
# No NEON assembly: the portable C paths are what every target here compiles.
target_compile_definitions(pple_png PRIVATE PNG_ARM_NEON_OPT=0)
target_link_libraries(pple_png PUBLIC pple_zlib)

# --- jpeg ---
set(_jpeg_src jaricom jcapimin jcapistd jcarith jccoefct jccolor jcdctmgr jchuff jcinit jcmainct
              jcmarker jcmaster jcomapi jcparam jcprepct jcsample jctrans jdapimin jdapistd jdarith
              jdatadst jdatasrc jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct jdmarker jdmaster
              jdmerge jdpostct jdsample jdtrans jerror jfdctflt jfdctfst jfdctint jidctflt jidctfst
              jidctint jmemmgr jmemnobs jquant1 jquant2 jutils)
list(TRANSFORM _jpeg_src PREPEND "${_jpeg}/")
list(TRANSFORM _jpeg_src APPEND ".c")
add_library(pple_jpeg STATIC ${_jpeg_src})
target_include_directories(pple_jpeg PUBLIC "${_jpeg}")

# --- freetype: TrueType outlines and the smooth rasteriser are all Noto Sans needs, but the
# stock module list (ftmodule.h) refers to every driver, so every driver is compiled. ---
set(_ft_src
  autofit/autofit.c base/ftbase.c base/ftbbox.c base/ftbitmap.c base/ftdebug.c base/ftglyph.c
  base/ftinit.c base/ftstroke.c base/ftsynth.c base/ftsystem.c bdf/bdf.c cache/ftcache.c
  cff/cff.c cid/type1cid.c gzip/ftgzip.c lzw/ftlzw.c pcf/pcf.c pfr/pfr.c psaux/psaux.c
  pshinter/pshinter.c psnames/psmodule.c raster/raster.c sfnt/sfnt.c smooth/smooth.c
  truetype/truetype.c type1/type1.c type42/type42.c winfonts/winfnt.c)
list(TRANSFORM _ft_src PREPEND "${_ft}/src/")
add_library(pple_freetype STATIC ${_ft_src})
target_include_directories(pple_freetype PUBLIC "${_ft}/include")
target_compile_definitions(pple_freetype PRIVATE FT2_BUILD_LIBRARY)

# --- SDL2_image: the game ships JPEG, PNG and BMP only ---
set(_img_src IMG IMG_bmp IMG_gif IMG_jpg IMG_lbm IMG_pcx IMG_png IMG_pnm IMG_svg IMG_tga IMG_tif
             IMG_webp IMG_xcf IMG_xpm IMG_xv IMG_xxx)
list(TRANSFORM _img_src PREPEND "${PPLE_SDL2_IMAGE_SRC}/")
list(TRANSFORM _img_src APPEND ".c")
add_library(pple_sdl2_image STATIC ${_img_src})
target_compile_definitions(pple_sdl2_image PRIVATE LOAD_BMP LOAD_JPG LOAD_PNG)
target_link_libraries(pple_sdl2_image PRIVATE pple_jpeg pple_png PUBLIC pple_sdl2)

# --- SDL2_ttf ---
add_library(pple_sdl2_ttf STATIC "${PPLE_SDL2_TTF_SRC}/SDL_ttf.c")
target_link_libraries(pple_sdl2_ttf PRIVATE pple_freetype PUBLIC pple_sdl2)

# <SDL2/SDL_image.h> and <SDL2/SDL_ttf.h>, the spelling the viewer uses.
file(COPY "${PPLE_SDL2_IMAGE_SRC}/SDL_image.h" "${PPLE_SDL2_TTF_SRC}/SDL_ttf.h"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/include/SDL2")
target_include_directories(pple_sdl2_image PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/include"
                                                  "${CMAKE_CURRENT_BINARY_DIR}/include/SDL2")
target_include_directories(pple_sdl2_ttf PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/include"
                                                "${CMAKE_CURRENT_BINARY_DIR}/include/SDL2")

foreach(_lib pple_zlib pple_png pple_jpeg pple_freetype pple_sdl2_image pple_sdl2_ttf)
  target_compile_definitions(${_lib} PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_SECURE_NO_DEPRECATE
                                             _CRT_NONSTDC_NO_DEPRECATE)
  if(MSVC)
    target_compile_options(${_lib} PRIVATE /w)  # upstream code, not ours to lint
  endif()
endforeach()
