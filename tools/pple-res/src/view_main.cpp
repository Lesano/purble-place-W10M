// pple-view entry point. See viewer/README.md for responsibility and state ownership.
#if !defined(PPLE_USE_SDL2) || defined(PPLE_HOST_VIEW)
// A PC build owns main(); the phone package lets WinMain call SDL_main.
#define SDL_MAIN_HANDLED
#endif
#include "viewer/app.hpp"
#if defined(PPLE_USE_SDL2) && !defined(PPLE_HOST_VIEW)
#include "viewer/wp81/phone_args.hpp"
#endif

int main(int argc, char** argv) {
#ifdef __EMSCRIPTEN__
    // The browser build hands the frame loop to the page: emscripten_set_main_loop unwinds this
    // stack instead of returning through it, so the session has to outlive main() rather than be
    // a local that the unwind would destroy.
    static pple::viewer::App app;
#else
    pple::viewer::App app;
#endif
#if defined(PPLE_USE_SDL2) && !defined(PPLE_HOST_VIEW)
    // A phone app gets no command line; read the packaged DLLs and WAV pack instead.
    const auto phone_args = pple::viewer::phone_default_args();
    std::vector<char*> phone_argv;
    phone_argv.reserve(phone_args.size());
    for (auto& s : phone_args) phone_argv.push_back(const_cast<char*>(s.c_str()));
    return app.run(static_cast<int>(phone_argv.size()), phone_argv.data());
#else
    return app.run(argc, argv);
#endif
}
