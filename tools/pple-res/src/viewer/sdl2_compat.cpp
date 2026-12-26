#include "sdl2_compat.hpp"

// Remove the compatibility macros here so the ::SDL_* / ::TTF_* calls below bind
// to the real SDL2 functions rather than to this file's own wrappers.
#undef SDL_WindowFlags
#undef SDL_AudioStream
#undef SDL_AUDIO_S16
#undef SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK
#undef SDL_IOStream
#undef SDL_EVENT_QUIT
#undef SDL_EVENT_MOUSE_MOTION
#undef SDL_EVENT_MOUSE_BUTTON_DOWN
#undef SDL_EVENT_KEY_DOWN
#undef SDL_EVENT_WINDOW_MOUSE_LEAVE
#undef SDL_Init
#undef SDL_InitSubSystem
#undef SDL_QuitSubSystem
#undef SDL_CreateWindow
#undef SDL_CreateRenderer
#undef SDL_GetRendererName
#undef SDL_GetRenderOutputSize
#undef SDL_SetRenderVSync
#undef SDL_RenderTexture
#undef SDL_RenderTextureRotated
#undef SDL_RenderFillRect
#undef SDL_GetTextureSize
#undef SDL_RenderReadPixels
#undef SDL_ConvertSurface
#undef SDL_CreateSurface
#undef SDL_FillSurfaceRect
#undef SDL_BlitSurface
#undef SDL_DestroySurface
#undef SDL_IOFromConstMem
#undef SDL_LoadBMP_IO
#ifdef PPLE_HAVE_SDL2_IMAGE
#undef IMG_Load_IO
#endif
#undef TTF_Init
#undef TTF_OpenFont
#undef TTF_GetFontHeight
#undef TTF_GetStringSize
#undef TTF_GetStringSizeWrapped
#undef TTF_RenderText_Blended
#undef TTF_RenderText_Blended_Wrapped
#undef SDL_OpenAudioDeviceStream
#undef SDL_SetAudioStreamGain
#undef SDL_PutAudioStreamData
#undef SDL_ResumeAudioStreamDevice
#undef SDL_GetAudioStreamQueued
#undef SDL_DestroyAudioStream
#undef SDL_PollEvent
#undef SDL_PushEvent

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#ifdef PPLE_HAVE_SDL2_IMAGE
#include <SDL2/SDL_image.h>
#endif

namespace pple::sdl2 {

bool Init(Uint32 flags) { return ::SDL_Init(flags) == 0; }
bool InitSubSystem(Uint32 flags) { return ::SDL_InitSubSystem(flags) == 0; }
void QuitSubSystem(Uint32 flags) { ::SDL_QuitSubSystem(flags); }

SDL_Window* CreateWindow(const char* title, int w, int h, Uint32 flags) {
    return ::SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              w, h, flags);
}

SDL_Renderer* CreateRenderer(SDL_Window* window, const char* driver) {
    return ::SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
}

const char* GetRendererName(SDL_Renderer* renderer) {
    static SDL_RendererInfo info{};
    if (::SDL_GetRendererInfo(renderer, &info) != 0) return "(unknown)";
    return info.name;
}

bool GetRenderOutputSize(SDL_Renderer* renderer, int* w, int* h) {
    return ::SDL_GetRendererOutputSize(renderer, w, h) == 0;
}

bool SetRenderVSync(SDL_Renderer* renderer, int vsync) {
    (void)renderer;
    // SDL2 has no renderer-level VSync call; the window's renderer was created with
    // PRESENTVSYNC, and SDL_GL_SetSwapInterval covers the GL backends when available.
    ::SDL_GL_SetSwapInterval(vsync);
    return true;
}

static SDL_Rect to_int_rect(const SDL_FRect* r) {
    if (r == nullptr) return SDL_Rect{0, 0, 0, 0};
    // SDL2's copy functions accept integer source rectangles. Round each component
    // symmetrically: adding 0.5 then truncating is wrong for negative coordinates
    // (C++ truncates toward zero), which can shift atlas crops on animated sprites.
    return SDL_Rect{static_cast<int>(std::lround(r->x)), static_cast<int>(std::lround(r->y)),
                    static_cast<int>(std::lround(r->w)), static_cast<int>(std::lround(r->h))};
}

bool RenderTexture(SDL_Renderer* renderer, SDL_Texture* texture,
                   const SDL_FRect* src, const SDL_FRect* dst) {
    SDL_Rect srcrect{};
    const SDL_Rect* src_ptr = nullptr;
    if (src != nullptr) {
        srcrect = to_int_rect(src);
        src_ptr = &srcrect;
    }
    return ::SDL_RenderCopyF(renderer, texture, src_ptr, dst) == 0;
}

bool RenderTextureRotated(SDL_Renderer* renderer, SDL_Texture* texture,
                          const SDL_FRect* src, const SDL_FRect* dst, double angle,
                          const SDL_FPoint* center, SDL_RendererFlip flip) {
    SDL_Rect srcrect{};
    const SDL_Rect* src_ptr = nullptr;
    if (src != nullptr) {
        srcrect = to_int_rect(src);
        src_ptr = &srcrect;
    }
    return ::SDL_RenderCopyExF(renderer, texture, src_ptr, dst, angle, center, flip) == 0;
}

bool RenderFillRect(SDL_Renderer* renderer, const SDL_FRect* rect) {
    return ::SDL_RenderFillRectF(renderer, rect) == 0;
}

bool GetTextureSize(SDL_Texture* texture, float* w, float* h) {
    int iw = 0, ih = 0;
    if (::SDL_QueryTexture(texture, nullptr, nullptr, &iw, &ih) != 0) return false;
    if (w != nullptr) *w = static_cast<float>(iw);
    if (h != nullptr) *h = static_cast<float>(ih);
    return true;
}

SDL_Surface* RenderReadPixels(SDL_Renderer* renderer, const SDL_Rect* rect) {
    int w = 0, h = 0;
    if (rect == nullptr) {
        if (::SDL_GetRendererOutputSize(renderer, &w, &h) != 0) return nullptr;
    } else {
        w = rect->w;
        h = rect->h;
    }
    SDL_Surface* surface = ::SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface == nullptr) return nullptr;
    if (::SDL_RenderReadPixels(renderer, rect, SDL_PIXELFORMAT_RGBA32,
                               surface->pixels, surface->pitch) != 0) {
        ::SDL_FreeSurface(surface);
        return nullptr;
    }
    return surface;
}

SDL_Surface* ConvertSurface(SDL_Surface* surface, Uint32 format) {
    return ::SDL_ConvertSurfaceFormat(surface, format, 0);
}

SDL_Surface* CreateSurface(int w, int h, Uint32 format) {
    return ::SDL_CreateRGBSurfaceWithFormat(0, w, h, SDL_BITSPERPIXEL(format), format);
}

bool FillSurfaceRect(SDL_Surface* surface, const SDL_Rect* rect, Uint32 color) {
    return ::SDL_FillRect(surface, rect, color) == 0;
}

bool BlitSurface(SDL_Surface* src, const SDL_Rect* srcrect, SDL_Surface* dst,
                 const SDL_Rect* dstrect) {
    SDL_Rect mutable_dst{};
    SDL_Rect* dst_ptr = nullptr;
    if (dstrect != nullptr) {
        mutable_dst = *dstrect;
        dst_ptr = &mutable_dst;
    }
    return ::SDL_UpperBlit(src, srcrect, dst, dst_ptr) == 0;
}

SDL_RWops* IOFromConstMem(const void* mem, std::size_t size) {
    return ::SDL_RWFromConstMem(mem, static_cast<int>(size));
}

SDL_Surface* LoadBMP_IO(SDL_RWops* io, bool closeio) {
    return ::SDL_LoadBMP_RW(io, closeio ? 1 : 0);
}

#ifdef PPLE_HAVE_SDL2_IMAGE
SDL_Surface* IMG_Load_IO(SDL_RWops* io, bool closeio) {
    return ::IMG_Load_RW(io, closeio ? 1 : 0);
}
#endif

bool TTF_Init() { return ::TTF_Init() == 0; }

TTF_Font* TTF_OpenFont(const char* file, float ptsize) {
    return ::TTF_OpenFont(file, std::max(1, static_cast<int>(ptsize + 0.5f)));
}

int TTF_GetFontHeight(TTF_Font* font) { return ::TTF_FontHeight(font); }

bool TTF_GetStringSize(TTF_Font* font, const char* text, std::size_t length, int* w, int* h) {
    (void)length;
    return ::TTF_SizeUTF8(font, text, w, h) == 0;
}

bool TTF_GetStringSizeWrapped(TTF_Font* font, const char* text, std::size_t length,
                              float wrap_width, int* w, int* h) {
    (void)length;
    const std::string s(text == nullptr ? "" : text);
    const int line_h = ::TTF_FontHeight(font);
    int widest = 0, lines = 0;
    std::size_t pos = 0;
    do {
        const std::size_t nl = s.find('\n', pos);
        const std::string line = s.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        int lw = 0, lh = 0;
        if (::TTF_SizeUTF8(font, line.c_str(), &lw, &lh) == 0 && lw > 0) {
            const int chunks = std::max(1, static_cast<int>(std::ceil(
                static_cast<double>(lw) / std::max(1.0f, wrap_width))));
            widest = std::max(widest, std::min(lw, static_cast<int>(wrap_width + 0.5f)));
            lines += chunks;
        } else {
            ++lines;
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    } while (true);
    if (w != nullptr) *w = widest;
    if (h != nullptr) *h = lines * line_h;
    return true;
}

SDL_Surface* TTF_RenderText_Blended(TTF_Font* font, const char* text, std::size_t length,
                                    SDL_Color fg) {
    (void)length;
    return ::TTF_RenderUTF8_Blended(font, text == nullptr ? "" : text, fg);
}

SDL_Surface* TTF_RenderText_Blended_Wrapped(TTF_Font* font, const char* text,
                                            std::size_t length, SDL_Color fg, Uint32 wrap) {
    (void)length;
    return ::TTF_RenderUTF8_Blended_Wrapped(font, text == nullptr ? "" : text, fg, wrap);
}

AudioStream* OpenAudioDeviceStream(int device_index, const SDL_AudioSpec* spec,
                                   void* callback, void* userdata) {
    (void)device_index;
    (void)callback;
    (void)userdata;
    if (spec == nullptr) return nullptr;
    SDL_AudioSpec want = *spec;
    want.callback = nullptr;
    want.userdata = nullptr;
    SDL_AudioSpec have{};
    const SDL_AudioDeviceID dev =
        ::SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_ANY_CHANGE);
    if (dev == 0) return nullptr;
    auto* stream = new AudioStream();
    stream->device = dev;
    stream->src = *spec;
    stream->dst = have;
    return stream;
}

bool SetAudioStreamGain(AudioStream* stream, float gain) {
    if (stream == nullptr) return false;
    stream->gain = gain;
    return true;
}

bool PutAudioStreamData(AudioStream* stream, const void* data, int len) {
    if (stream == nullptr || len <= 0) return false;
    std::vector<std::uint8_t> buf(static_cast<const std::uint8_t*>(data),
                                  static_cast<const std::uint8_t*>(data) + len);
    if (stream->gain != 1.0f && stream->dst.format == AUDIO_S16SYS) {
        auto* samples = reinterpret_cast<Sint16*>(buf.data());
        const std::size_t count = buf.size() / sizeof(Sint16);
        for (std::size_t i = 0; i < count; ++i) {
            samples[i] = static_cast<Sint16>(std::clamp(
                static_cast<int>(samples[i] * stream->gain), -32768, 32767));
        }
    }
    SDL_AudioCVT cvt;
    if (::SDL_BuildAudioCVT(&cvt, stream->src.format, stream->src.channels, stream->src.freq,
                            stream->dst.format, stream->dst.channels, stream->dst.freq) < 0) {
        return false;
    }
    if (cvt.needed) {
        buf.resize(static_cast<std::size_t>(buf.size() * cvt.len_ratio) + 64);
        cvt.len = len;
        cvt.buf = buf.data();
        if (::SDL_ConvertAudio(&cvt) != 0) return false;
        return ::SDL_QueueAudio(stream->device, cvt.buf, static_cast<Uint32>(cvt.len_cvt)) == 0;
    }
    return ::SDL_QueueAudio(stream->device, buf.data(), static_cast<Uint32>(buf.size())) == 0;
}

bool ResumeAudioStreamDevice(AudioStream* stream) {
    if (stream == nullptr) return false;
    ::SDL_PauseAudioDevice(stream->device, 0);
    return true;
}

int GetAudioStreamQueued(AudioStream* stream) {
    if (stream == nullptr) return 0;
    return static_cast<int>(::SDL_GetQueuedAudioSize(stream->device));
}

void DestroyAudioStream(AudioStream* stream) {
    if (stream == nullptr) return;
    ::SDL_CloseAudioDevice(stream->device);
    delete stream;
}

int PollEvent(SDL_Event* event) {
    SDL_Event raw;
    while (::SDL_PollEvent(&raw) != 0) {
        if (raw.type == SDL_WINDOWEVENT && raw.window.event == SDL_WINDOWEVENT_LEAVE) {
            *event = SDL_Event{};
            event->type = kWindowMouseLeave;
            return 1;
        }
        *event = raw;
        return 1;
    }
    return 0;
}

int PushEvent(SDL_Event* event) {
    SDL_Event raw = *event;
    if (raw.type == SDL_KEYDOWN) {
        raw.key.state = SDL_PRESSED;
    }
    return ::SDL_PushEvent(&raw);
}

} // namespace pple::sdl2
