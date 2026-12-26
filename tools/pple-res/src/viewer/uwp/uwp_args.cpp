#include "uwp_args.hpp"

#ifdef PPLE_USE_SDL2
#include <SDL2/SDL.h>
#endif

#include <cstdio>

namespace pple::viewer {

std::vector<std::string> uwp_default_args() {
    std::vector<std::string> args;
#ifdef PPLE_USE_SDL2
    const char* base = SDL_GetBasePath();
    const std::string root = base != nullptr ? std::string(base) : std::string();
#else
    const std::string root;
#endif
    // Arrange: <root>game\... resources first (non-flag arguments), then the mode flags.
    // Everything is inside InstalledLocation, so no file-picker capability is needed.
    const std::string game = root + "game\\";
    args.push_back("pple-view");
    args.push_back(game + "PurblePlace.dll");
    args.push_back(game + "PurblePlace2.dll");
    args.push_back(game + "CardGames.dll");
    args.push_back("--menu");
    args.push_back("--mui");
    args.push_back(game + "en-US\\PurblePlace.exe.mui");
    args.push_back("--audio-dir");
    args.push_back(root + "audio");
    args.push_back("--font");
    args.push_back(root + "fonts\\NotoSans-Regular.ttf");
    return args;
}

} // namespace pple::viewer
