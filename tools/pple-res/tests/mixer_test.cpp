// The SDL2 audio channel mixer: a repeated effect must overlap itself instead of queueing, two
// loud channels must clip rather than wrap, and a channel's own gain must apply.
#define SDL_MAIN_HANDLED
#include "../src/viewer/sdl2_compat.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}
std::vector<Sint16> level(double seconds, Sint16 value) {
    return std::vector<Sint16>(static_cast<std::size_t>(seconds * 44100.0) * 2, value);
}
bool put(SDL_AudioStream* s, const std::vector<Sint16>& pcm) {
    return SDL_PutAudioStreamData(s, pcm.data(), static_cast<int>(pcm.size() * sizeof(Sint16))) &&
           SDL_ResumeAudioStreamDevice(s);
}
}  // namespace

int main() {
    const char* file = "mixer_test.raw";
    SDL_setenv("SDL_AUDIODRIVER", "disk", 1);  // the mixed output goes to a file, not a speaker
    SDL_setenv("SDL_DISKAUDIOFILE", file, 1);
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        std::printf("FAIL audio init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = 44100;
    SDL_AudioStream* quiet = SDL_OpenAudioDeviceStream(0, &spec, nullptr, nullptr);
    SDL_AudioStream* loud = SDL_OpenAudioDeviceStream(0, &spec, nullptr, nullptr);
    check(quiet != nullptr && loud != nullptr, "two channels share the device");
    if (quiet == nullptr || loud == nullptr) return 1;
    SDL_SetAudioStreamGain(quiet, 0.5f);

    const auto effect = level(1.0, 8000);  // 4000 after the gain
    put(quiet, effect);
    SDL_Delay(300);
    put(quiet, effect);
    const int queued = SDL_GetAudioStreamQueued(quiet);
    check(queued <= static_cast<int>(effect.size() * sizeof(Sint16)),
          "a repeat plays over the first copy, not after it");
    SDL_Delay(1300);
    check(SDL_GetAudioStreamQueued(quiet) == 0, "both copies finished together");

    const auto peak = level(0.2, 30000);
    put(loud, peak);
    put(loud, peak);
    SDL_Delay(500);
    SDL_DestroyAudioStream(quiet);
    SDL_DestroyAudioStream(loud);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);

    std::ifstream in(file, std::ios::binary);
    const std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto* pcm = reinterpret_cast<const Sint16*>(raw.data());
    std::size_t single = 0, both = 0, clipped = 0, other = 0;
    for (std::size_t i = 0; i < raw.size() / sizeof(Sint16); ++i) {
        if (pcm[i] == 4000) ++single;
        else if (pcm[i] == 8000) ++both;
        else if (pcm[i] == 32767) ++clipped;
        else if (pcm[i] != 0 && pcm[i] != 30000) ++other;
    }
    std::printf("samples: one copy %zu, both copies %zu, clipped %zu, unexpected %zu\n", single, both,
                clipped, other);
    check(both > 0, "the two copies were mixed");
    check(single + 2 * both == 2 * effect.size(), "no sample of either copy was lost");
    check(clipped > 0, "two loud voices clip instead of wrapping");
    check(other == 0, "nothing else reached the output");
    std::remove(file);
    return failures == 0 ? 0 : 1;
}
