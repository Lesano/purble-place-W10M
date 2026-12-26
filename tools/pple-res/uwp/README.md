# Windows 10 Mobile / UWP ARM32 build

This port runs the reconstruction on Windows 10 Mobile (ARM32, UWP app container) while keeping
the desktop (SDL3) and web (Emscripten) builds intact.

## Why SDL2 on UWP

SDL3 explicitly rejects Windows RT/UWP (`SDL_platform_defines.h`: *Windows RT/UWP is no longer
supported in SDL*), so the UWP target links UWP-built **SDL2** plus `SDL2_ttf` and `SDL2_image`.
`src/viewer/sdl2_compat.hpp`/`.cpp` translate the small set of SDL3 APIs the viewer uses; desktop
and web never include that shim (`PPLE_USE_SDL2` is defined only for `WindowsStore`).

Media Foundation is unavailable in the UWP app container (`PPLE_USE_MEDIA_FOUNDATION=OFF`, so
`pple_audio` links `wma_stub.cpp`). Audio comes from a WAV pack generated on desktop with
`pple-res audio-pack` and passed via `--audio-dir`.

## Toolchain and dependencies

- Visual Studio 2017 (`v141`) with the ARM toolchain and Windows 10 SDK `10.0.19041.0`.
- UWP ARM32 SDL2 prefixes built separately (do not overwrite the desktop SDL trees):
  - `tools/third_party/SDL2-uwp-arm` (SDL2, WinRT/Direct3D11/WASAPI backend)
  - `tools/third_party/SDL2_ttf-uwp-arm` (with its vendored FreeType/HarfBuzz submodules)
  - `tools/third_party/SDL2_image-uwp-arm` (stb backend: PNG/JPEG/BMP)
- Game resource DLLs (`PurblePlace.dll`, `PurblePlace2.dll`, `CardGames.dll`,
  `en-US/PurblePlace.exe.mui`) and the WAV pack are **read from the AppX package**, never
  committed into source control.

## Build

```powershell
& 'C:\Program Files\CMake\bin\cmake.exe' -S tools/pple-res -B build/pple-uwp-arm `
  -G 'Visual Studio 15 2017' -A ARM -T v141 `
  -DCMAKE_SYSTEM_NAME=WindowsStore -DCMAKE_SYSTEM_VERSION=10.0.19041.0 `
  -DCMAKE_CXX_STANDARD=17 -DPPLE_USE_MEDIA_FOUNDATION=OFF -DPPLE_BUILD_VIEW=ON `
  -DBUILD_TESTING=OFF
& 'C:\Program Files\CMake\bin\cmake.exe' --build build/pple-uwp-arm --config Release
```

`pple-view.exe` is built as a Windows GUI ARM32 executable whose `WinMain`
(`src/viewer/uwp/uwp_winrt_main.cpp`) calls `SDL_WinRTRunApp(SDL_main, NULL)`. UWP activation
carries no command line, so `src/viewer/uwp/uwp_args.cpp` builds the viewer's argv from
`SDL_GetBasePath()` (the package's InstalledLocation):

```
game\PurblePlace.dll game\PurblePlace2.dll game\CardGames.dll
--menu --mui game\en-US\PurblePlace.exe.mui
--audio-dir audio --font fonts\NotoSans-Regular.ttf
```

`src/viewer/uwp/SDL2-WinRTResources.rc` / `SDL2-WinRTResource_BlankCursor.cur` are SDL2's
public-domain WinRT blank-cursor resources (needed by SDL2's cursor hiding on WinRT).

## Generate the WAV pack (desktop, once)

```powershell
.\build\pple-res\pple-res.exe audio-pack ".\Purble Place\PurblePlace.dll" `
  ".\Purble Place\PurblePlace2.dll" ".\Purble Place\CardGames.dll" --out .\build\audio-pack
```

## Package and sign

```powershell
powershell -ExecutionPolicy Bypass -File tools\pple-res\uwp\new-dev-cert.ps1
powershell -ExecutionPolicy Bypass -File tools\pple-res\uwp\package-uwp.ps1 `
  -Pfx .\build\pple-uwp-arm\uwp-package\uwp-dev.pfx -PfxPassword PurbleDev123
```

`package-uwp.ps1` stages `pple-view.exe`, the three UWP SDL2 DLLs, `NotoSans-Regular.ttf`,
`audio\*.wav`, the game DLLs/MUI and an AppX manifest (`MinVersion=10.0.15063.0`,
`TargetVersion=10.0.19041.0`, `Microsoft.VCLibs.140.00` ARM dependency), then calls
`makeappx pack` and optionally `signtool sign`. Output:
`build/pple-uwp-arm/uwp-package/PurblePlaceReconstruction_1.0.0.0_arm.appx` (~76 MB, 163 files).

The certificate's `Subject` must match the manifest `Publisher` (`CN=PurblePlaceUWP` by default).
The `.pfx`/`.cer` land under `build/`, not in source control.

## Deploy to a Windows 10 Mobile device

1. On the phone: **Settings → Update & Security → For developers → Developer mode**.
2. Trust the generated `uwp-dev.cer` on the phone (Device Portal → Certificates, or install the
   `.cer` into Trusted People / Trusted Root).
3. Connect over USB or LAN and either:
   - use Windows Device Portal → **Apps → Deploy** (install `uwp-dev.cer` and the `.appx`, plus
     `Microsoft.VCLibs.arm.14.00.appx` if asked), or
   - `WinAppDeployCmd.exe devices` then
     `WinAppDeployCmd.exe install -file <path>\PurblePlaceReconstruction_1.0.0.0_arm.appx -ip <phone-ip>`
     with `-dependency <path>\Microsoft.VCLibs.arm.14.00.appx` if VCLibs is missing.

## Verified / not yet verified

- Verified: ARM32 v141 compile and link; `WinMain`/GUI subsystem imports `SDL_WinRTRunApp` from
  the UWP `SDL2.dll`; `makeappx` schema validation succeeds (163 files, 76.1 MB); the signed
  package passes Authenticode hash validation (chain trust is inherently untrusted on the dev PC
  until `uwp-dev.cer` is installed); desktop MSVC core tests pass (5/5).
- Not yet verified: activation/gameplay on a physical Lumia (no W10M device was connected to
  `WinAppDeployCmd devices` during this build), touch sizing/scaling on a phone display, and
  VCLibs availability on a given W10M build. The desktop SDL3 viewer cannot be rebuilt in this
  workspace because no SDL3 MinGW development tree is present here; all desktop changes are
  guarded by `#ifdef PPLE_USE_SDL2` / `WindowsStore` branches.
