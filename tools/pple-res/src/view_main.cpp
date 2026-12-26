// pple-view entry point. See viewer/README.md for responsibility and state ownership.
#ifndef PPLE_USE_SDL2
// Desktop SDL3 uses its own WinMain/bootstrap; UWP SDL2 lets WinMain call SDL_main.
#define SDL_MAIN_HANDLED
#endif
#include "viewer/app.hpp"
#ifdef PPLE_USE_SDL2
#include "viewer/uwp/uwp_args.hpp"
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
#ifdef PPLE_USE_SDL2
    // UWP activation carries no command line; read the packaged DLLs and WAV pack instead.
    const auto uwp_args = pple::viewer::uwp_default_args();
    std::vector<char*> uwp_argv;
    uwp_argv.reserve(uwp_args.size());
    for (auto& s : uwp_args) uwp_argv.push_back(const_cast<char*>(s.c_str()));
    return app.run(static_cast<int>(uwp_argv.size()), uwp_argv.data());
#else
    return app.run(argc, argv);
#endif
}
