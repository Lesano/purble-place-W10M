// Windows Phone 8.1 process entry point for SDL2's non-XAML CoreApplication model, equivalent to
// SDL2's public-domain src/main/winrt/SDL_winrt_main_NonXAML.cpp but in standard C++: SDL2 itself
// provides the C++/CX IFrameworkView.
#include <SDL2/SDL_main.h>
#include <SDL2/SDL_hints.h>
#include <windows.h>

int CALLBACK WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    // Let the viewer handle the phone's hardware Back button (SDLK_AC_BACK).
    SDL_SetHint(SDL_HINT_WINRT_HANDLE_BACK_BUTTON, "1");
    // The manifest only chooses the first orientation; this keeps the phone in landscape.
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    return SDL_WinRTRunApp(SDL_main, NULL);
}
