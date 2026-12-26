# Purble Place Reconstruction — Windows 10 Mobile

An ARM32 / UWP port of the [Purble Place reconstruction](https://github.com/Areshkew/purble-place-decomp), adapted to run on Windows 10 Mobile devices.

The project uses SDL2 with the WinRT backend and packages the game as a sideloadable AppX.

> **Current release: 1.1.1.1**
>
> **Status: Experimental.** The application builds, installs and runs on real Windows 10 Mobile hardware. Rendering, audio, touch controls and the games are being improved continuously; some animation, graphics and sound issues may remain.

**Tested device:** Nokia Lumia 950 XL — Windows 10 Mobile 1709 (build 10.0.15254.490).

This repository currently targets **Windows 10 Mobile only**. Windows Phone 8.1 support is not included in this release.

---

## Features

- Windows 10 Mobile ARM32 / UWP application.
- SDL2 rendering through the WinRT backend.
- SDL2, SDL2_image and SDL2_ttf ARM32 runtime libraries.
- WAV audio pack generated from the original game's WMA resources.
- Noto Sans font integration.
- Landscape-oriented game presentation.
- Automated ARM32 build, AppX packaging and signing scripts.
- Development certificate generation for sideloading.

## Downloads

Download the latest AppX package from the repository's [GitHub Releases](https://github.com/Lesano/purble-place-W10M/releases).

The release package is intended for **Windows 10 Mobile ARM32**. You will also need the matching public development certificate (.cer) provided with the release.

## Installation

1. Download the `.appx` package and its matching `.cer` certificate from the release.
2. Transfer the certificate to your Windows 10 Mobile device and install/trust it.
3. Deploy the AppX using Windows Device Portal or `WinAppDeployCmd`.
4. Launch **Purble Place** from the app list.

The certificate used to trust the package must match the certificate used to sign that AppX. Installing the certificate on your PC does not install it on the phone.

### Windows Device Portal

1. Enable Developer Mode and Device Portal on the phone.
2. Connect the phone and PC to the same network.
3. Open the phone's Windows Device Portal in a browser.
4. Install/trust the matching certificate if required by the device.
5. Open **Apps → Deploy**, select the AppX package and deploy it.

### WinAppDeployCmd

List connected devices:

```powershell
WinAppDeployCmd.exe devices
```

Install the package:

```powershell
WinAppDeployCmd.exe install `
    -file ".\\PurblePlaceReconstruction_1.1.1.1_arm.appx" `
    -ip PHONE_IP
```

Replace `PHONE_IP` with the phone's IP address. Use the actual AppX filename if you are installing a different release.

---

## Building from source

### Requirements

- Windows 10 or Windows 11 (64-bit).
- Visual Studio 2017 with the Desktop development with C++ and Universal Windows Platform workloads.
- MSVC v141 ARM build tools.
- Windows 10 SDK 10.0.19041.0.
- CMake and Ninja.
- PowerShell.
- The original game resource files (not included in this repository).

The Windows SDK installation must include `MakeAppx.exe` and `SignTool.exe`.

### SDL2 dependencies

The repository uses precompiled ARM32/UWP versions of:

| Library | Purpose |
| --- | --- |
| SDL2 | Multimedia and rendering |
| SDL2_image | Image loading |
| SDL2_ttf | TrueType font rendering |

Expected directory layout:

```text
tools/third_party/
├── SDL2-uwp-arm/
│   ├── bin/SDL2.dll
│   ├── include/SDL2/
│   └── lib/SDL2.lib
├── SDL2_image-uwp-arm/
│   ├── bin/SDL2_image.dll
│   ├── include/SDL2/
│   └── lib/SDL2_image.lib
└── SDL2_ttf-uwp-arm/
    ├── bin/SDL2_ttf.dll
    ├── include/SDL2/
    └── lib/SDL2_ttf.lib
```

These dependencies are already built for 32-bit ARM; you do not need to compile SDL2 yourself.

### Original game resources

The original game files are **not included**. Provide your own legally obtained copy and place the required files in `Purble Place/` at the repository root:

```text
Purble Place/
├── PurblePlace.dll
├── PurblePlace2.dll
├── CardGames.dll
├── en-US/
│   └── PurblePlace.exe.mui
└── fr-FR/
    └── PurblePlace.exe.mui   (optional)
```

Do not commit these proprietary files or redistribute them with your source-code changes.

### 1. Clone the repository

```powershell
git clone https://github.com/Lesano/purble-place-W10M.git
cd purble-place-W10M
```

Add your original game resources to the `Purble Place` directory.

### 2. Build the host resource tool

Open an x64 Visual Studio 2017 developer environment and run:

```powershell
cmake -S tools/pple-res -B build/host-ninja -G Ninja `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_CXX_STANDARD=17 `
    -DPPLE_BUILD_VIEW=OFF `
    -DBUILD_TESTING=OFF `
    -DPPLE_USE_MEDIA_FOUNDATION=ON

cmake --build build/host-ninja --target pple-res
```

The executable is created at `build/host-ninja/pple-res.exe`.

### 3. Generate the WAV audio pack

The phone build uses WAV files so it does not need to decode the original WMA resources on-device.

```powershell
.\\build\\host-ninja\\pple-res.exe audio-pack `
    ".\\Purble Place\\PurblePlace.dll" `
    ".\\Purble Place\\CardGames.dll" `
    --out .\\build\\audio
```

The generated files are placed in `build/audio/`.

### 4. Build, package and sign the ARM32 AppX

The root-level `build-uwp-arm.ps1` script configures the ARM cross-compiler, builds the application, creates a development certificate if one does not already exist, then packages and signs the AppX.

Build a release with an explicit four-part version:

```powershell
.\\build-uwp-arm.ps1 -Version "1.1.1.1"
```

For a clean rebuild:

```powershell
.\\build-uwp-arm.ps1 -Clean -Version "1.1.1.1"
```

The script expects Visual Studio 2017, CMake, Ninja, the Windows 10 SDK, the SDL2 dependencies, the game resources and the generated WAV pack to be available.

The output is written to:

```text
build/pple-uwp-arm/uwp-package/
├── PurblePlaceReconstruction_1.1.1.1_arm.appx
├── uwp-dev.cer
└── uwp-dev.pfx
```

The exact AppX filename follows the version supplied to the build script. Keep `uwp-dev.pfx` private: it contains the signing key and must never be committed or published. The public `.cer` is the certificate to distribute alongside a sideloaded package.

The default development-certificate password in the scripts is `PurbleDev123`. For anything beyond local development, change the password and protect the private PFX.

### Manual build (advanced)

If you prefer to run CMake manually, initialize the Visual Studio 2017 ARM cross-compilation environment:

```bat
call "%VS150COMNTOOLS%..\\..\\VC\\Auxiliary\\Build\\vcvarsall.bat" x64_arm
```

Then configure and compile:

```powershell
cmake -S tools/pple-res -B build/pple-uwp-arm -G Ninja `
    -DCMAKE_SYSTEM_NAME=WindowsStore `
    -DCMAKE_SYSTEM_VERSION=10.0.19041.0 `
    -DCMAKE_CXX_COMPILER=cl `
    -DCMAKE_CXX_STANDARD=17 `
    -DCMAKE_BUILD_TYPE=Release `
    -DPPLE_BUILD_VIEW=ON `
    -DBUILD_TESTING=OFF `
    -DPPLE_USE_MEDIA_FOUNDATION=OFF `
    -DPPLE_SDL2_ROOT="$PWD/tools/third_party/SDL2-uwp-arm" `
    -DPPLE_SDL2_IMAGE_ROOT="$PWD/tools/third_party/SDL2_image-uwp-arm" `
    -DPPLE_SDL2_TTF_ROOT="$PWD/tools/third_party/SDL2_ttf-uwp-arm"

cmake --build build/pple-uwp-arm --target pple-view
```

To package manually, see `tools/pple-res/uwp/package-uwp.ps1`. The package script accepts `-Version`, `-Pfx` and `-PfxPassword` parameters.

---

## Known issues

This is an active reconstruction and some parts may not yet behave exactly like the original game.

- Some sound effects may be missing or inconsistent.
- Some sprites and animations still need rendering fixes.
- Comfy Cakes may show visual artefacts during certain cake and conveyor animations.
- Behaviour and performance may vary between Windows 10 Mobile devices.

Bug reports with device model, Windows 10 Mobile build and reproduction steps are welcome.

## AI Usage & Disclosure

This project uses Artificial Intelligence (AI) tools as part of its development process. AI-assisted tools may be used for programming, debugging, code review, documentation, research and development support.

AI is one of the tools used in this project, alongside human development, testing and decision-making.

**If you are uncomfortable with the use of AI in this project, please feel free not to use it.**

By using this project, you acknowledge that AI-assisted tools may have contributed to parts of its development.

## Project structure

```text
purble-place-W10M/
├── build-uwp-arm.ps1       # Automated ARM32 build and packaging
├── tools/
│   └── pple-res/
│       ├── src/
│       └── uwp/            # AppX packaging and certificate scripts
├── tools/third_party/      # SDL2 ARM32 dependencies
├── fonts/
│   └── NotoSans-Regular.ttf
├── Purble Place/           # Local game resources; not tracked
├── build/                  # Generated files; not tracked
└── README.md
```

## Credits

- **[Areshkew — Purble Place Decompilation](https://github.com/Areshkew/purble-place-decomp)** — Original C++ reconstruction and resource analysis this port builds upon.
- **[SDL](https://www.libsdl.org/)** — SDL project contributors.
- **[SDL_image](https://github.com/libsdl-org/SDL_image)** — SDL image-loading library and contributors.
- **[SDL_ttf](https://github.com/libsdl-org/SDL_ttf)** — SDL TrueType font library and contributors.
- **[FreeType](https://freetype.org/)** — Font rendering technology.
- **[Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans)** — Google and Noto project contributors.

The original Purble Place game, artwork, sounds and proprietary resources remain the property of their respective copyright holders. SDL and other third-party dependencies retain their own licences and notices.

## Disclaimer

This is an independent, unofficial community project. It is not affiliated with, endorsed by or sponsored by Microsoft or the original authors of Purble Place.

The source code does not grant permission to redistribute proprietary game files or third-party assets.
