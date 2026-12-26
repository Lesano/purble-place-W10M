# Purble Place for Windows 10 Mobile

**ARM32 / UWP port of Purble Place for Windows 10 Mobile.** This fork focuses on running the reconstructed game on Lumia devices. The desktop SDL3 viewer and WebAssembly build are not part of this fork; the small command-line resource tool is still built on the PC because it prepares the WAV files required by the phone.

> **Status:** experimental. The ARM32 package builds and installs, but gameplay, audio, font rendering and animation still need testing on real devices. Tested so far on a Lumia 950 XL running Windows 10 Mobile 1709 (10.0.15254.490). Do not expect every feature to work perfectly yet.

## What you need

### PC build environment
- Windows 10/11, 64-bit.
- Visual Studio 2017 with **Desktop development with C++**, **Universal Windows Platform development**, and the **MSVC v141 ARM build tools**.
- Windows 10 SDK **10.0.19041.0**.
- CMake 3.20 or newer.
- Windows 10 SDK tools: `makeappx.exe` and `signtool.exe`.

### ARM32 SDL libraries
Place the UWP ARM32 builds in these exact folders (the folder names matter):

```text
tools/third_party/
  SDL2-uwp-arm/
  SDL2_image-uwp-arm/
  SDL2_ttf-uwp-arm/
```

Each prefix must contain its ARM32 headers under `include` and libraries under `lib`; the runtime DLLs must be under `bin`. SDL2 must be built with the WinRT / UWP backend. SDL2_image and SDL2_ttf must also target ARM32/UWP.

### Your Purble Place files
Copy the following files from a legitimate Windows 7 installation into a folder named `Purble Place` at the repository root:

```text
Purble Place/
  PurblePlace.dll
  PurblePlace2.dll
  CardGames.dll
  en-US/
    PurblePlace.exe.mui
```

The game binaries and assets are not included in this repository.

## Build and package

Open **Developer Command Prompt for VS 2017** (or a PowerShell where VS 2017 and CMake are available), then run these commands from the repository root.

### 1. Build the PC resource tool

This tool extracts the original WMA effects into WAV files. It is a host utility, not the phone app.

```powershell
cmake -S tools/pple-res -B build/host -G "Visual Studio 15 2017" -A x64 -DCMAKE_CXX_STANDARD=17 -DPPLE_BUILD_VIEW=OFF -DBUILD_TESTING=OFF -DPPLE_USE_MEDIA_FOUNDATION=ON
cmake --build build/host --config Release --target pple-res
```

### 2. Generate the WAV audio pack

```powershell
.\build\host\Release\pple-res.exe audio-pack ".\Purble Place\PurblePlace.dll" ".\Purble Place\PurblePlace2.dll" ".\Purble Place\CardGames.dll" --out .\build\audio-pack
```

### 3. Build the Windows 10 Mobile ARM32 app

```powershell
cmake -S tools/pple-res -B build/pple-uwp-arm -G "Visual Studio 15 2017" -A ARM -T v141 -DCMAKE_SYSTEM_NAME=WindowsStore -DCMAKE_SYSTEM_VERSION=10.0.19041.0 -DCMAKE_CXX_STANDARD=17 -DPPLE_USE_MEDIA_FOUNDATION=OFF -DPPLE_BUILD_VIEW=ON -DBUILD_TESTING=OFF
cmake --build build/pple-uwp-arm --config Release --target pple-view
```

If CMake cannot find the SDL libraries, check that the three `tools/third_party/SDL*-uwp-arm` folders have the expected `include`, `lib` and `bin` layout.

### 4. Create a signing certificate and signed AppX

Run once to create a development certificate:

```powershell
powershell -ExecutionPolicy Bypass -File tools\pple-res\uwp\new-dev-cert.ps1
```

Then package and sign using that same certificate:

```powershell
powershell -ExecutionPolicy Bypass -File tools\pple-res\uwp\package-uwp.ps1 -Pfx .\build\pple-uwp-arm\uwp-package\uwp-dev.pfx -PfxPassword PurbleDev123
```

The signed package is created at:

```text
build/pple-uwp-arm/uwp-package/PurblePlaceReconstruction_1.0.0.0_arm.appx
```

**Important:** install the matching `uwp-dev.cer` on the phone before deploying the signed AppX. The certificate subject must match the package publisher (`CN=PurblePlaceUWP` by default). Keep the PFX private; never commit it.

## Install on the Lumia

1. Enable **Developer mode** in Settings → Update & Security → For developers.
2. Copy `uwp-dev.cer` to the phone and install/trust it. If using Device Portal, open its Certificates page and upload the CER.
3. Connect the phone and PC to the same network, then open Windows Device Portal on the phone.
4. In **Apps → Deploy**, select the signed `.appx` and deploy it. If the portal requests the ARM `Microsoft.VCLibs.14.00` dependency, install the ARM package supplied by the Windows 10 SDK / Microsoft first.
5. Launch **Purble Place** from the app list.

Alternative deployment from a PC with Windows 10 SDK:

```powershell
WinAppDeployCmd.exe devices
WinAppDeployCmd.exe install -file ".\build\pple-uwp-arm\uwp-package\PurblePlaceReconstruction_1.0.0.0_arm.appx" -ip PHONE_IP
```

If the phone reports a signature error such as `0x800B0100`, the AppX is unsigned or the wrong package was selected. Re-run the packaging command with `-Pfx` and install the matching CER.

## Clean rebuild

To remove generated build files and start again:

```powershell
Remove-Item -Recurse -Force build -ErrorAction SilentlyContinue
```

Then repeat the build steps above. The source tree does not need to be cleaned.

## Project layout

- `tools/pple-res/src/` — shared resource reader, game logic and viewer.
- `tools/pple-res/src/viewer/uwp/` — Windows 10 Mobile entry point and SDL2 WinRT resources.
- `tools/pple-res/src/viewer/sdl2_compat.cpp` — SDL3 API compatibility layer implemented over SDL2.
- `tools/pple-res/uwp/` — AppX manifest generation, signing and packaging scripts.
- `tools/third_party/` — local ARM32 SDL dependencies (ignored by Git).
- `Purble Place/` — local game files (ignored by Git).

## Notes

- The UWP app uses SDL2 because SDL3 does not support Windows RT/UWP.
- WMA decoding is done on the PC; the phone receives the generated WAV pack.
- The package targets ARM32 and declares Windows 10.0.15063.0 as its minimum version.
- The project uses the original game data supplied by the user; no Microsoft game binaries are distributed here.
