// WinRT/UWP process entry point for SDL2's non-XAML CoreApplication model.
// Equivalent to SDL2's public-domain src/main/winrt/SDL_winrt_main_NonXAML.cpp,
// without /ZW C++/CX (the viewer itself is standard C++17; SDL2.dll provides
// the C++/CX IFrameworkView implementation).
#include <SDL2/SDL_main.h>
#include <SDL2/SDL_hints.h>
#include <windows.h>

#ifdef _MSC_VER
#pragma comment(lib, "runtimeobject.lib")
#endif

int CALLBACK WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    // Let the viewer handle the phone's hardware Back button (SDLK_AC_BACK).
    SDL_SetHint(SDL_HINT_WINRT_HANDLE_BACK_BUTTON, "1");
    return SDL_WinRTRunApp(SDL_main, NULL);
}
