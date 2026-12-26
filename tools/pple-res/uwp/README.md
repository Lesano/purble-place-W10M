# Windows 10 Mobile / UWP ARM32

This directory contains the packaging and deployment workflow for the ARM32 Lumia app. The fork no longer includes a desktop game viewer or a WebAssembly build. A native PC build of `pple-res` is still used as a host utility to convert the original WMA effects into WAV files.

## Dependencies

- Visual Studio 2017, v141, ARM32 toolchain and Windows 10 SDK 10.0.19041.0.
- CMake 3.20+.
- UWP ARM32 SDL2, SDL2_image and SDL2_ttf prefixes in `tools/third_party/`:
  - `SDL2-uwp-arm`
  - `SDL2_image-uwp-arm`
  - `SDL2_ttf-uwp-arm`
- The user's own `PurblePlace.dll`, `PurblePlace2.dll`, `CardGames.dll`, and `en-US/PurblePlace.exe.mui` in the root `Purble Place/` folder.

See the repository root [README](../../../README.md) for the complete, simplified host-tool build, WAV generation, ARM32 compile, AppX signing and Lumia installation steps.

## Package details

The app is a UWP ARM32 GUI executable. Its WinRT entry point calls `SDL_WinRTRunApp`; because UWP activation has no command line, `uwp_args.cpp` builds the game/resource paths from `SDL_GetBasePath()`.

The AppX includes:
- `pple-view.exe` and the three SDL2 ARM32 runtime DLLs;
- `fonts/NotoSans-Regular.ttf`;
- the generated WAV audio pack;
- the user's game resource DLLs and English MUI file.

The package declares Windows 10.0.15063.0 as its minimum version and depends on ARM `Microsoft.VCLibs.140.00`. The development certificate subject must match the package publisher (`CN=PurblePlaceUWP` by default). Never commit the private PFX.

## Current status

The ARM32 build and AppX signing path have been exercised. Runtime rendering, font loading, audio continuity, touch interaction and animation still require validation on physical Lumia devices and may have known issues.
