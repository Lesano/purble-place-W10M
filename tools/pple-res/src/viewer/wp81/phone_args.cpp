#include "phone_args.hpp"

#include <SDL2/SDL.h>

namespace pple::viewer {

std::vector<std::string> phone_default_args() {
    const char* base = SDL_GetBasePath();
    const std::string root = base != nullptr ? base : "";
    // The game's desktop DLLs are read as plain data: tools/wp81/package.ps1 gives them a neutral
    // extension so that the phone's installer does not take them for the app's own code.
    const std::string game = root + "game\\";
    return {"pple-view",
            game + "PurblePlace.dat", game + "PurblePlace2.dat", game + "CardGames.dat",
            "--menu",
            "--mui", game + "PurblePlace.mui.dat",
            "--audio-dir", root + "audio",
            "--font", root + "fonts\\NotoSans-Regular.ttf"};
}

} // namespace pple::viewer
