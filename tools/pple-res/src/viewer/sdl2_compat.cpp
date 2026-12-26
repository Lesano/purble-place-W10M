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
#include <cstdint>
#include <limits>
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

    const int left   = static_cast<int>(std::lround(r->x));
    const int top    = static_cast<int>(std::lround(r->y));
    const int right  = static_cast<int>(std::lround(r->x + r->w));
    const int bottom = static_cast<int>(std::lround(r->y + r->h));

    return SDL_Rect{
        left,
        top,
        std::max(0, right - left),
        std::max(0, bottom - top)
    };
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

// SDL2 has one physical output device. Each SDL3-style AudioStream is only a
// logical channel whose samples are mixed by this callback.
struct AudioStream {
    SDL_AudioSpec src{};
    float gain = 1.0f;
    std::vector<Sint16> samples; // interleaved AUDIO_S16SYS stereo at mixer rate
    std::size_t read_sample = 0;
    bool active = false;
};

namespace {
struct AudioMixer {
    SDL_AudioDeviceID device = 0;
    SDL_AudioSpec spec{};
    std::vector<AudioStream*> streams;
};

AudioMixer g_audio_mixer;

void SDLCALL mix_audio(void* userdata, Uint8* output, int length) {
    auto* mixer = static_cast<AudioMixer*>(userdata);
    if (output == nullptr || length <= 0) return;
    std::memset(output, 0, static_cast<std::size_t>(length));
    if (mixer == nullptr) return;

    auto* mixed = reinterpret_cast<Sint16*>(output);
    const std::size_t output_samples = static_cast<std::size_t>(length) / sizeof(Sint16);
    for (AudioStream* stream : mixer->streams) {
        if (stream == nullptr || !stream->active || stream->read_sample >= stream->samples.size())
            continue;
        const std::size_t available = stream->samples.size() - stream->read_sample;
        const std::size_t count = std::min(available, output_samples);
        for (std::size_t i = 0; i < count; ++i) {
            const int sample = static_cast<int>(mixed[i]) + static_cast<int>(
                std::lrint(static_cast<double>(stream->samples[stream->read_sample + i]) * stream->gain));
            mixed[i] = static_cast<Sint16>(std::clamp(sample, -32768, 32767));
        }
        stream->read_sample += count;
        if (stream->read_sample >= stream->samples.size()) {
            stream->samples.clear();
            stream->read_sample = 0;
        }
    }
}

bool ensure_audio_device() {
    if (g_audio_mixer.device != 0) return true;
    SDL_AudioSpec want{};
    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = mix_audio;
    want.userdata = &g_audio_mixer;

    SDL_AudioSpec have{};
    const SDL_AudioDeviceID device = ::SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (device == 0) return false;
    // The callback mixer deliberately uses a fixed format. If the device cannot
    // provide it, fail cleanly rather than interpreting samples incorrectly.
    if (have.format != AUDIO_S16SYS || have.channels != 2 || have.freq != 44100) {
        ::SDL_CloseAudioDevice(device);
        return false;
    }
    g_audio_mixer.device = device;
    g_audio_mixer.spec = have;
    return true;
}
} // namespace

AudioStream* OpenAudioDeviceStream(int device_index, const SDL_AudioSpec* spec,
                                   void* callback, void* userdata) {
    (void)device_index;
    (void)callback;
    (void)userdata;
    if (spec == nullptr || spec->freq <= 0 || spec->channels == 0) return nullptr;
    if (!ensure_audio_device()) return nullptr;

    auto* stream = new AudioStream();
    stream->src = *spec;
    ::SDL_LockAudioDevice(g_audio_mixer.device);
    g_audio_mixer.streams.push_back(stream);
    ::SDL_UnlockAudioDevice(g_audio_mixer.device);
    return stream;
}

bool SetAudioStreamGain(AudioStream* stream, float gain) {
    if (stream == nullptr) return false;
    const float safe_gain = std::max(0.0f, gain);
    if (g_audio_mixer.device != 0) ::SDL_LockAudioDevice(g_audio_mixer.device);
    stream->gain = safe_gain;
    if (g_audio_mixer.device != 0) ::SDL_UnlockAudioDevice(g_audio_mixer.device);
    return true;
}

bool PutAudioStreamData(AudioStream* stream, const void* data, int len) {
    if (stream == nullptr || data == nullptr || len <= 0 || g_audio_mixer.device == 0) return false;

    // Convert each source stream to the one shared mixer format before queuing it.
    SDL_AudioCVT cvt{};
    const int conversion = ::SDL_BuildAudioCVT(&cvt, stream->src.format, stream->src.channels,
        stream->src.freq, AUDIO_S16SYS, 2, 44100);
    if (conversion < 0) return false;

    std::vector<Uint8> converted;
    const Uint8* pcm = static_cast<const Uint8*>(data);
    int pcm_length = len;
    if (conversion > 0) {
        const std::size_t capacity = static_cast<std::size_t>(len) *
            static_cast<std::size_t>(std::max(1, cvt.len_mult));
        converted.resize(capacity);
        std::memcpy(converted.data(), data, static_cast<std::size_t>(len));
        cvt.buf = converted.data();
        cvt.len = len;
        if (::SDL_ConvertAudio(&cvt) != 0) return false;
        pcm = converted.data();
        pcm_length = cvt.len_cvt;
    }
    if (pcm_length <= 0 || (pcm_length % static_cast<int>(sizeof(Sint16))) != 0) return false;

    const auto* samples = reinterpret_cast<const Sint16*>(pcm);
    const std::size_t sample_count = static_cast<std::size_t>(pcm_length) / sizeof(Sint16);
    ::SDL_LockAudioDevice(g_audio_mixer.device);
    // Compact only on the producer thread, never in the real-time callback.
    if (stream->read_sample != 0) {
        stream->samples.erase(stream->samples.begin(),
            stream->samples.begin() + static_cast<std::ptrdiff_t>(stream->read_sample));
        stream->read_sample = 0;
    }
    stream->samples.insert(stream->samples.end(), samples, samples + sample_count);
    ::SDL_UnlockAudioDevice(g_audio_mixer.device);
    return true;
}

bool ResumeAudioStreamDevice(AudioStream* stream) {
    if (stream == nullptr || g_audio_mixer.device == 0) return false;
    ::SDL_LockAudioDevice(g_audio_mixer.device);
    stream->active = true;
    ::SDL_UnlockAudioDevice(g_audio_mixer.device);
    ::SDL_PauseAudioDevice(g_audio_mixer.device, 0);
    return true;
}

int GetAudioStreamQueued(AudioStream* stream) {
    if (stream == nullptr || g_audio_mixer.device == 0) return 0;
    ::SDL_LockAudioDevice(g_audio_mixer.device);
    const std::size_t remaining = stream->samples.size() - stream->read_sample;
    ::SDL_UnlockAudioDevice(g_audio_mixer.device);
    const std::size_t bytes = remaining * sizeof(Sint16);
    return bytes > static_cast<std::size_t>(std::numeric_limits<int>::max())
        ? std::numeric_limits<int>::max() : static_cast<int>(bytes);
}

void DestroyAudioStream(AudioStream* stream) {
    if (stream == nullptr) return;
    const SDL_AudioDeviceID device = g_audio_mixer.device;
    if (device != 0) {
        ::SDL_LockAudioDevice(device);
        auto& streams = g_audio_mixer.streams;
        streams.erase(std::remove(streams.begin(), streams.end(), stream), streams.end());
        ::SDL_UnlockAudioDevice(device);
    }
    delete stream;
    if (g_audio_mixer.streams.empty() && g_audio_mixer.device != 0) {
        const SDL_AudioDeviceID old_device = g_audio_mixer.device;
        g_audio_mixer.device = 0;
        ::SDL_CloseAudioDevice(old_device);
        g_audio_mixer.spec = SDL_AudioSpec{};
    }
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
