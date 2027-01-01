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
#include <memory>
#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#ifdef PPLE_HAVE_SDL2_IMAGE
#include <SDL2/SDL_image.h>
#endif

#ifdef PPLE_WP81
void wp81_hide_status_bar();  // tools/wp81/wp81_shell.cpp
#endif
#ifdef PPLE_TOUCH_TEST
void wp81_describe_window(char* out, unsigned size);
#endif

namespace pple::sdl2 {

bool Init(Uint32 flags) { return ::SDL_Init(flags) == 0; }
bool InitSubSystem(Uint32 flags) { return ::SDL_InitSubSystem(flags) == 0; }
void QuitSubSystem(Uint32 flags) { ::SDL_QuitSubSystem(flags); }

SDL_Window* CreateWindow(const char* title, int w, int h, Uint32 flags) {
#ifdef PPLE_WP81
    wp81_hide_status_bar();
#endif
#ifdef PPLE_HOST_VIEW
    // SDL2 drops every draw call of a hidden window, so a capture would be blank.  Put the
    // capture window outside the desktop instead.
    if ((flags & SDL_WINDOW_HIDDEN) != 0) {
        flags = (flags & ~static_cast<Uint32>(SDL_WINDOW_HIDDEN)) | SDL_WINDOW_BORDERLESS |
                SDL_WINDOW_SKIP_TASKBAR;
        return ::SDL_CreateWindow(title, -8000, -8000, w, h, flags);
    }
#endif
    return ::SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              w, h, flags);
}

SDL_Renderer* CreateRenderer(SDL_Window* window, const char* driver) {
    // SDL3 filters scaled textures linearly by default; SDL2 picks the nearest texel, which makes
    // the 800x496 art jagged on every screen that is not exactly that size.
    ::SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    return ::SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
}

bool RendererHasVSync(SDL_Renderer* renderer) {
    SDL_RendererInfo info{};
    return ::SDL_GetRendererInfo(renderer, &info) == 0 &&
           (info.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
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

bool SetRenderClipRect(SDL_Renderer* renderer, const SDL_Rect* rect) {
    return ::SDL_RenderSetClipRect(renderer, rect) == 0;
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
    // The same greedy break TTF_RenderUTF8_Blended_Wrapped uses (spaces, tabs and line ends), so
    // the box measured here is the box that gets drawn.
    const auto is_delimiter = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    const std::string s(text == nullptr ? "" : text);
    const int limit = std::max(1, static_cast<int>(wrap_width + 0.5f));
    int widest = 0, lines = 0;
    std::size_t start = 0;
    do {
        std::size_t stop = s.find_first_of("\r\n", start);
        std::size_t next = s.size();
        if (stop == std::string::npos) {
            stop = s.size();
        } else {
            next = stop + 1;
            if (s[stop] == '\r' && next < s.size() && s[next] == '\n') ++next;
        }
        int line_w = 0;
        for (;;) {
            while (stop > start && is_delimiter(s[stop - 1])) --stop;
            if (stop == start) break;
            int line_h = 0;
            if (::TTF_SizeUTF8(font, s.substr(start, stop - start).c_str(), &line_w, &line_h) != 0)
                return false;
            if (line_w <= limit) break;
            std::size_t back = stop;
            while (back > start && !is_delimiter(s[back - 1])) --back;
            if (back == start) break;  // one word wider than the box
            stop = next = back;
        }
        widest = std::max(widest, std::min(line_w, limit));
        ++lines;
        start = next;
    } while (start < s.size());
    const int skip = ::TTF_FontLineSkip(font);
    if (w != nullptr) *w = widest;
    if (h != nullptr) *h = std::max(::TTF_FontHeight(font), skip) + skip * (lines - 1);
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
// logical channel whose sounds are mixed by this callback.
//
// A sound put on a stream starts at once, over whatever that stream is still playing: appending
// it to a queue made every quick repeat of an effect (flipping cards, tapping tools) play late.
using Pcm = std::vector<Sint16>; // interleaved AUDIO_S16SYS stereo at mixer rate

struct Voice {
    std::shared_ptr<const Pcm> pcm;
    std::size_t read_sample = 0;
};

struct AudioStream {
    SDL_AudioSpec src{};
    float gain = 1.0f;
    std::vector<Voice> voices;
    bool active = false;
    // The last buffer converted to the mixer format. The viewer puts the same decoded event each
    // time, so the resampling is paid once rather than on every tap.
    const void* cached_data = nullptr;
    int cached_length = 0;
    std::shared_ptr<const Pcm> cached_pcm;
};

namespace {
// Copies of one effect that may overlap; the oldest gives way beyond that.
constexpr std::size_t kVoicesPerStream = 4;

struct AudioMixer {
    SDL_AudioDeviceID device = 0;
    SDL_AudioSpec spec{};
    std::vector<AudioStream*> streams;
    std::vector<float> sum;  // sized when the device opens, so the callback never allocates
};

AudioMixer g_audio_mixer;

void SDLCALL mix_audio(void* userdata, Uint8* output, int length) {
    auto* mixer = static_cast<AudioMixer*>(userdata);
    if (output == nullptr || length <= 0) return;
    std::memset(output, 0, static_cast<std::size_t>(length));
    if (mixer == nullptr) return;

    auto* mixed = reinterpret_cast<Sint16*>(output);
    const std::size_t output_samples =
        std::min(static_cast<std::size_t>(length) / sizeof(Sint16), mixer->sum.size());
    std::fill(mixer->sum.begin(), mixer->sum.end(), 0.0f);
    bool any = false;
    for (AudioStream* stream : mixer->streams) {
        if (stream == nullptr || !stream->active) continue;
        for (Voice& voice : stream->voices) {
            if (voice.read_sample >= voice.pcm->size()) continue;
            const std::size_t count =
                std::min(voice.pcm->size() - voice.read_sample, output_samples);
            const Sint16* in = voice.pcm->data() + voice.read_sample;
            for (std::size_t i = 0; i < count; ++i)
                mixer->sum[i] += static_cast<float>(in[i]) * stream->gain;
            voice.read_sample += count;
            any = true;
        }
    }
    if (!any) return;
    // Clip the finished sum, not each partial one: clamping after every voice distorted
    // sounds that cancel each other out.
    for (std::size_t i = 0; i < output_samples; ++i)
        mixed[i] = static_cast<Sint16>(std::clamp(mixer->sum[i], -32768.0f, 32767.0f));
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
    // The device starts paused, so the callback cannot run before this is ready.
    g_audio_mixer.sum.assign(static_cast<std::size_t>(have.samples) * have.channels, 0.0f);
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

    std::shared_ptr<const Pcm> pcm;
    if (stream->cached_data == data && stream->cached_length == len) {
        pcm = stream->cached_pcm;
    } else {
        // Convert the source to the one shared mixer format.
        SDL_AudioCVT cvt{};
        const int conversion = ::SDL_BuildAudioCVT(&cvt, stream->src.format, stream->src.channels,
            stream->src.freq, AUDIO_S16SYS, 2, 44100);
        if (conversion < 0) return false;
        std::vector<Uint8> converted(static_cast<std::size_t>(len) *
            static_cast<std::size_t>(conversion > 0 ? std::max(1, cvt.len_mult) : 1));
        std::memcpy(converted.data(), data, static_cast<std::size_t>(len));
        int pcm_length = len;
        if (conversion > 0) {
            cvt.buf = converted.data();
            cvt.len = len;
            if (::SDL_ConvertAudio(&cvt) != 0) return false;
            pcm_length = cvt.len_cvt;
        }
        if (pcm_length <= 0 || (pcm_length % static_cast<int>(sizeof(Sint16))) != 0) return false;
        auto samples = std::make_shared<Pcm>(static_cast<std::size_t>(pcm_length) / sizeof(Sint16));
        std::memcpy(samples->data(), converted.data(), static_cast<std::size_t>(pcm_length));
        pcm = std::move(samples);
        stream->cached_data = data;
        stream->cached_length = len;
        stream->cached_pcm = pcm;
    }

    ::SDL_LockAudioDevice(g_audio_mixer.device);
    auto& voices = stream->voices;
    voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& voice) {
        return voice.read_sample >= voice.pcm->size();
    }), voices.end());
    if (voices.size() >= kVoicesPerStream) voices.erase(voices.begin());
    voices.push_back(Voice{std::move(pcm), 0});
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
    std::size_t remaining = 0;
    for (const Voice& voice : stream->voices)
        remaining = std::max(remaining, voice.pcm->size() - voice.read_sample);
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

#ifdef PPLE_TOUCH_TEST
namespace {
struct TouchTest {
    float finger_x = -1.0f, finger_y = -1.0f;
    int mouse_x = -1, mouse_y = -1;
    unsigned downs = 0, ups = 0, clicks = 0;
} touch_test;
} // namespace

void DrawTouchTest(SDL_Window* window, SDL_Renderer* renderer, ::TTF_Font* font) {
    int ww = 0, wh = 0, ow = 0, oh = 0;
    ::SDL_GetWindowSize(window, &ww, &wh);
    ::SDL_GetRendererOutputSize(renderer, &ow, &oh);
    char lines[2][256];
    wp81_describe_window(lines[0], sizeof lines[0]);
    SDL_snprintf(lines[1], sizeof lines[1],
                 "window %dx%d  output %dx%d  finger %.3f,%.3f  click %d,%d  down %u up %u clicks %u",
                 ww, wh, ow, oh, touch_test.finger_x, touch_test.finger_y, touch_test.mouse_x,
                 touch_test.mouse_y, touch_test.downs, touch_test.ups, touch_test.clicks);
    ::SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    // A red cross where the game received the touch.
    ::SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    const SDL_Rect across{touch_test.mouse_x - ow / 30, touch_test.mouse_y - 2, ow / 15, 5};
    const SDL_Rect down{touch_test.mouse_x - 2, touch_test.mouse_y - ow / 30, 5, ow / 15};
    ::SDL_RenderFillRect(renderer, &across);
    ::SDL_RenderFillRect(renderer, &down);
    int y = 0;
    for (const char* line : lines) {
        SDL_Surface* text = font == nullptr ? nullptr
            : ::TTF_RenderUTF8_Blended(font, line, SDL_Color{255, 255, 0, 255});
        if (text == nullptr) continue;
        const float scale = static_cast<float>(ow) * 0.98f / static_cast<float>(text->w);
        const SDL_Rect where{0, y, static_cast<int>(static_cast<float>(text->w) * scale),
                             static_cast<int>(static_cast<float>(text->h) * scale)};
        ::SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
        ::SDL_RenderFillRect(renderer, &where);
        if (SDL_Texture* texture = ::SDL_CreateTextureFromSurface(renderer, text)) {
            ::SDL_RenderCopy(renderer, texture, nullptr, &where);
            ::SDL_DestroyTexture(texture);
        }
        ::SDL_FreeSurface(text);
        y += where.h;
    }
}
#endif

int PollEvent(SDL_Event* event) {
    SDL_Event raw;
    while (::SDL_PollEvent(&raw) != 0) {
#ifdef PPLE_TOUCH_TEST
        if (raw.type == SDL_FINGERDOWN || raw.type == SDL_FINGERMOTION) {
            touch_test.finger_x = raw.tfinger.x;
            touch_test.finger_y = raw.tfinger.y;
        }
        if (raw.type == SDL_FINGERDOWN) ++touch_test.downs;
        if (raw.type == SDL_FINGERUP) ++touch_test.ups;
        if (raw.type == SDL_MOUSEBUTTONDOWN) {
            ++touch_test.clicks;
            touch_test.mouse_x = raw.button.x;
            touch_test.mouse_y = raw.button.y;
        }
#endif
        if (raw.type == SDL_WINDOWEVENT && raw.window.event == SDL_WINDOWEVENT_LEAVE) {
            *event = SDL_Event{};
            event->type = kWindowMouseLeave;
            return 1;
        }
        if (raw.type == SDL_MOUSEBUTTONUP && raw.button.which == SDL_TOUCH_MOUSEID) {
            // A lifted finger points at nothing, so what it touched must not stay highlighted.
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
