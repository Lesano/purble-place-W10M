#pragma once

// SDL3 -> SDL2 compatibility layer for the Windows Phone 8.1 build.
// SDL3 dropped Windows RT/UWP (SDL_platform_defines.h: "Windows RT/UWP is no longer
// supported in SDL"), so the phone target links SDL2 + SDL2_ttf (+ SDL2_image when
// available) and translates the small set of SDL3 APIs the viewer uses in
// sdl2_compat.cpp.  Desktop and web keep SDL3 unchanged and never include this file.

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#ifdef PPLE_HAVE_SDL2_IMAGE
#include <SDL2/SDL_image.h>
#endif
#include <cstddef>

namespace pple::sdl2 {
// Opaque logical channel. All channels share one physical SDL2 audio device;
// the implementation mixes their PCM data in the device callback.
struct AudioStream;

bool Init(Uint32 flags);
bool InitSubSystem(Uint32 flags);
void QuitSubSystem(Uint32 flags);
SDL_Window* CreateWindow(const char* title, int w, int h, Uint32 flags);
SDL_Renderer* CreateRenderer(SDL_Window* window, const char* driver);
const char* GetRendererName(SDL_Renderer* renderer);
bool GetRenderOutputSize(SDL_Renderer* renderer, int* w, int* h);
bool SetRenderVSync(SDL_Renderer* renderer, int vsync);
#ifdef PPLE_TOUCH_TEST
void DrawTouchTest(SDL_Window* window, SDL_Renderer* renderer, ::TTF_Font* font);
#endif
bool RenderTexture(SDL_Renderer* renderer, SDL_Texture* texture,
                   const SDL_FRect* src, const SDL_FRect* dst);
bool RenderTextureRotated(SDL_Renderer* renderer, SDL_Texture* texture,
                          const SDL_FRect* src, const SDL_FRect* dst, double angle,
                          const SDL_FPoint* center, SDL_RendererFlip flip);
bool RendererHasVSync(SDL_Renderer* renderer);
bool SetRenderClipRect(SDL_Renderer* renderer, const SDL_Rect* rect);
bool RenderFillRect(SDL_Renderer* renderer, const SDL_FRect* rect);
bool GetTextureSize(SDL_Texture* texture, float* w, float* h);
SDL_Surface* RenderReadPixels(SDL_Renderer* renderer, const SDL_Rect* rect);
SDL_Surface* ConvertSurface(SDL_Surface* surface, Uint32 format);
SDL_Surface* CreateSurface(int w, int h, Uint32 format);
bool FillSurfaceRect(SDL_Surface* surface, const SDL_Rect* rect, Uint32 color);
bool BlitSurface(SDL_Surface* src, const SDL_Rect* srcrect, SDL_Surface* dst,
                 const SDL_Rect* dstrect);
SDL_RWops* IOFromConstMem(const void* mem, std::size_t size);
SDL_Surface* LoadBMP_IO(SDL_RWops* io, bool closeio);
#ifdef PPLE_HAVE_SDL2_IMAGE
SDL_Surface* IMG_Load_IO(SDL_RWops* io, bool closeio);
#endif

bool TTF_Init();
TTF_Font* TTF_OpenFont(const char* file, float ptsize);
int TTF_GetFontHeight(TTF_Font* font);
bool TTF_GetStringSize(TTF_Font* font, const char* text, std::size_t length, int* w, int* h);
bool TTF_GetStringSizeWrapped(TTF_Font* font, const char* text, std::size_t length,
                              float wrap_width, int* w, int* h);
SDL_Surface* TTF_RenderText_Blended(TTF_Font* font, const char* text, std::size_t length,
                                    SDL_Color fg);
SDL_Surface* TTF_RenderText_Blended_Wrapped(TTF_Font* font, const char* text,
                                            std::size_t length, SDL_Color fg, Uint32 wrap);

AudioStream* OpenAudioDeviceStream(int device_index, const SDL_AudioSpec* spec,
                                   void* callback, void* userdata);
bool SetAudioStreamGain(AudioStream* stream, float gain);
bool PutAudioStreamData(AudioStream* stream, const void* data, int len);
bool ResumeAudioStreamDevice(AudioStream* stream);
int GetAudioStreamQueued(AudioStream* stream);
void DestroyAudioStream(AudioStream* stream);

// SDL_WINDOWEVENT_LEAVE (SDL2) translated into an SDL3-style event type by PollEvent.
constexpr Uint32 kWindowMouseLeave = SDL_USEREVENT + 7;
int PollEvent(SDL_Event* event);
int PushEvent(SDL_Event* event);
} // namespace pple::sdl2

#define SDL_WindowFlags Uint32
#define SDL_AudioStream ::pple::sdl2::AudioStream
#define SDL_AUDIO_S16 AUDIO_S16SYS
#define SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK 0
#define SDL_IOStream SDL_RWops

#define SDL_EVENT_QUIT SDL_QUIT
#define SDL_EVENT_MOUSE_MOTION SDL_MOUSEMOTION
#define SDL_EVENT_MOUSE_BUTTON_DOWN SDL_MOUSEBUTTONDOWN
#define SDL_EVENT_KEY_DOWN SDL_KEYDOWN
#define SDL_EVENT_WINDOW_MOUSE_LEAVE ::pple::sdl2::kWindowMouseLeave

// SDL3 names letter keycodes with uppercase macros but lowercase values ('a'..'z');
// SDL2 spells the same values SDLK_a..SDLK_z.
#define SDLK_A SDLK_a
#define SDLK_B SDLK_b
#define SDLK_C SDLK_c
#define SDLK_D SDLK_d
#define SDLK_E SDLK_e
#define SDLK_F SDLK_f
#define SDLK_G SDLK_g
#define SDLK_H SDLK_h
#define SDLK_I SDLK_i
#define SDLK_J SDLK_j
#define SDLK_K SDLK_k
#define SDLK_L SDLK_l
#define SDLK_M SDLK_m
#define SDLK_N SDLK_n
#define SDLK_O SDLK_o
#define SDLK_P SDLK_p
#define SDLK_Q SDLK_q
#define SDLK_R SDLK_r
#define SDLK_S SDLK_s
#define SDLK_T SDLK_t
#define SDLK_U SDLK_u
#define SDLK_V SDLK_v
#define SDLK_W SDLK_w
#define SDLK_X SDLK_x
#define SDLK_Y SDLK_y
#define SDLK_Z SDLK_z

#define SDL_Init ::pple::sdl2::Init
#define SDL_InitSubSystem ::pple::sdl2::InitSubSystem
#define SDL_QuitSubSystem ::pple::sdl2::QuitSubSystem
#define SDL_CreateWindow ::pple::sdl2::CreateWindow
#define SDL_CreateRenderer ::pple::sdl2::CreateRenderer
#define SDL_GetRendererName ::pple::sdl2::GetRendererName
#define SDL_GetRenderOutputSize ::pple::sdl2::GetRenderOutputSize
#define SDL_SetRenderVSync ::pple::sdl2::SetRenderVSync
#define SDL_RenderTexture ::pple::sdl2::RenderTexture
#define SDL_RenderTextureRotated ::pple::sdl2::RenderTextureRotated
#define SDL_SetRenderClipRect ::pple::sdl2::SetRenderClipRect
#define SDL_RenderFillRect ::pple::sdl2::RenderFillRect
#define SDL_GetTextureSize ::pple::sdl2::GetTextureSize
#define SDL_RenderReadPixels ::pple::sdl2::RenderReadPixels
#define SDL_ConvertSurface ::pple::sdl2::ConvertSurface
#define SDL_CreateSurface ::pple::sdl2::CreateSurface
#define SDL_FillSurfaceRect ::pple::sdl2::FillSurfaceRect
#undef SDL_BlitSurface // SDL2 defines SDL_BlitSurface as SDL_UpperBlit
#define SDL_BlitSurface ::pple::sdl2::BlitSurface
#define SDL_DestroySurface ::SDL_FreeSurface
#define SDL_IOFromConstMem ::pple::sdl2::IOFromConstMem
#define SDL_LoadBMP_IO ::pple::sdl2::LoadBMP_IO
#ifdef PPLE_HAVE_SDL2_IMAGE
#define IMG_Load_IO ::pple::sdl2::IMG_Load_IO
#endif

#define TTF_Init ::pple::sdl2::TTF_Init
#define TTF_OpenFont ::pple::sdl2::TTF_OpenFont
#define TTF_GetFontHeight ::pple::sdl2::TTF_GetFontHeight
#define TTF_GetStringSize ::pple::sdl2::TTF_GetStringSize
#define TTF_GetStringSizeWrapped ::pple::sdl2::TTF_GetStringSizeWrapped
#define TTF_RenderText_Blended ::pple::sdl2::TTF_RenderText_Blended
#define TTF_RenderText_Blended_Wrapped ::pple::sdl2::TTF_RenderText_Blended_Wrapped

#define SDL_OpenAudioDeviceStream ::pple::sdl2::OpenAudioDeviceStream
#define SDL_SetAudioStreamGain ::pple::sdl2::SetAudioStreamGain
#define SDL_PutAudioStreamData ::pple::sdl2::PutAudioStreamData
#define SDL_ResumeAudioStreamDevice ::pple::sdl2::ResumeAudioStreamDevice
#define SDL_GetAudioStreamQueued ::pple::sdl2::GetAudioStreamQueued
#define SDL_DestroyAudioStream ::pple::sdl2::DestroyAudioStream

#define SDL_PollEvent ::pple::sdl2::PollEvent
#define SDL_PushEvent ::pple::sdl2::PushEvent
