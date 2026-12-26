# Purble Place for Windows 10 Mobile

An experimental **ARM32 / UWP port** of the Purble Place reconstruction, focused on bringing the classic Windows game to Windows 10 Mobile devices.

This project builds upon the original reconstruction by [Areshkew](https://github.com/Areshkew/purble-place-decomp), adapting its codebase and build system for Windows 10 Mobile using SDL2 and the UWP/WinRT platform.

> **Project status: Experimental**
>
> The application successfully builds, packages, installs and launches on real Windows 10 Mobile hardware. Font rendering is working, but audio playback, animations and general gameplay still require testing and improvements.

**Tested device:** Nokia Lumia 950 XL — Windows 10 Mobile 1709 (10.0.15254.490).

---

## Features

- Windows 10 Mobile ARM32 support.
- UWP application packaging.
- SDL2 rendering using the WinRT backend.
- Precompiled ARM32 SDL2 dependencies included in the repository.
- WAV audio pack generated on the PC.
- Noto Sans font integration.
- Automated AppX packaging.
- Development certificate generation and package signing.

This fork focuses on Windows 10 Mobile. Desktop SDL3 and WebAssembly targets are not part of this project.

## Requirements

### Development environment

- Windows 10 or Windows 11 (64-bit).
- Visual Studio 2017 Community or compatible installation.
- Desktop development with C++ workload.
- Universal Windows Platform development workload.
- MSVC v141 ARM build tools.
- Windows 10 SDK 10.0.19041.0.
- CMake.
- Ninja.
- PowerShell.

The Windows SDK must provide the AppX packaging and signing tools (`MakeAppx.exe` and `SignTool.exe`).

### Included SDL dependencies

The repository includes precompiled ARM32/UWP versions of the following libraries:

| Library | Purpose |
|---|---|
| SDL2 | Multimedia and rendering |
| SDL2_image | Image loading |
| SDL2_ttf | TrueType font rendering |

Directory structure:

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

All three libraries are built for 32-bit ARM.

**You do not need to compile SDL2, SDL2_image or SDL2_ttf yourself.** Their precompiled binaries, import libraries and headers are already included.

### Original game resources

The original Purble Place game files are not included in this repository.

You must provide your own legally obtained game resources.

Place the required files in a directory named `Purble Place` at the repository root:

```text
Purble Place/
├── PurblePlace.dll
├── CardGames.dll
└── en-US/
    └── PurblePlace.exe.mui
```

These files are used by the resource extraction tool and audio conversion process.

Do not commit proprietary game files to this repository.

---

## Getting the source code

Clone the repository:

```powershell
git clone https://github.com/Lesano/purble-place-W10M.git
cd purble-place-W10M
```

Make sure the original game resources are available in the `Purble Place` directory.

## Building the project

All commands below should be executed from the repository root.

### 1. Build the host resource tool

The resource tool runs on your PC. It extracts and converts the original WMA audio resources into WAV files for Windows 10 Mobile.

Open an x64 Visual Studio 2017 developer environment.

Configure the host build:

```powershell
cmake -S tools/pple-res -B build/host-ninja -G Ninja `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_CXX_STANDARD=17 `
    -DPPLE_BUILD_VIEW=OFF `
    -DBUILD_TESTING=OFF `
    -DPPLE_USE_MEDIA_FOUNDATION=ON
```

Compile:

```powershell
cmake --build build/host-ninja --target pple-res
```

The executable will be generated at:

```text
build/host-ninja/pple-res.exe
```

### 2. Generate the WAV audio pack

Run the following command:

```powershell
.\build\host-ninja\pple-res.exe audio-pack `
    ".\Purble Place\PurblePlace.dll" `
    ".\Purble Place\CardGames.dll" `
    --out .\build\audio
```

The generated WAV files will be placed in:

```text
build/audio/
```

The mobile application uses these WAV files instead of relying on WMA decoding on the phone.

### 3. Configure the ARM32 compiler environment

Open a new x64 Native Tools Command Prompt for Visual Studio 2017.

Initialize the ARM cross-compilation environment:

```bat
call "%VS150COMNTOOLS%..\..\VC\Auxiliary\Build\vcvarsall.bat" x64_arm
```

If the environment variable is unavailable, run `vcvarsall.bat` directly from your Visual Studio 2017 installation directory.

Check that the ARM compiler is available:

```bat
cl
```

### 4. Configure the UWP ARM32 build

From the repository root, configure the application:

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
```

The CMake configuration uses the precompiled SDL dependencies included in this repository.

### 5. Compile the application

```powershell
cmake --build build/pple-uwp-arm --target pple-view
```

The executable should be generated at:

```text
build/pple-uwp-arm/pple-view.exe
```

---

## Packaging the application

The project includes scripts for generating a development certificate and creating an AppX package.

### 1. Generate a development certificate

Run:

```powershell
.\tools\pple-res\uwp\new-dev-cert.ps1
```

The script generates a development signing certificate in the package output directory.

Default certificate password:

```text
PurbleDev123
```

Keep the private `.pfx` certificate secure. Never commit private signing certificates or passwords.

### 2. Create and sign the AppX package

Use the generated PFX file:

```powershell
.\tools\pple-res\uwp\package-uwp.ps1 `
    -Pfx "PATH_TO_YOUR_CERTIFICATE.pfx" `
    -PfxPassword "PurbleDev123"
```

Replace `PATH_TO_YOUR_CERTIFICATE.pfx` with the actual path of the generated certificate.

The resulting package is generated in:

```text
build/pple-uwp-arm/uwp-package/
```

The expected package name is:

```text
PurblePlaceReconstruction_1.0.0.0_arm.appx
```

The packaging script stages the executable, SDL runtime DLLs, game resources, fonts and generated audio files before creating the AppX package.

---

## Installing on Windows 10 Mobile

### Using Windows Device Portal

1. Enable Developer Mode on your phone.
2. Connect your phone and PC to the same network.
3. Open Windows Device Portal on the phone.
4. Install or trust the matching development certificate.
5. Navigate to **Apps → Deploy**.
6. Select the generated `.appx` package.
7. Deploy the application.
8. Launch Purble Place from the application list.

If Windows requests additional framework dependencies, install the appropriate ARM version before deploying the application.

### Using WinAppDeployCmd

You can also use the deployment utility included with the Windows SDK.

List connected devices:

```powershell
WinAppDeployCmd.exe devices
```

Install the package:

```powershell
WinAppDeployCmd.exe install `
    -file ".\build\pple-uwp-arm\uwp-package\PurblePlaceReconstruction_1.0.0.0_arm.appx" `
    -ip PHONE_IP
```

Replace `PHONE_IP` with your phone's IP address.

---

## Troubleshooting

### CMake cannot find SDL dependencies

Check that all three dependency directories exist and contain their `include`, `lib` and `bin` folders.

Make sure you initialized the ARM compiler environment before configuring the UWP build.

### The application builds but does not launch

Check that:

- The package targets ARM32.
- All required runtime DLLs are included.
- The development certificate is trusted.
- Required framework dependencies are installed.

### Audio is missing or unstable

Check that:

- The WAV audio pack was generated successfully.
- `build/audio` contains the expected WAV files.
- The packaging script copied the audio files into the package staging directory.

### AppX signature errors

Make sure the certificate used to sign the AppX matches the publisher configured in the application manifest.

If necessary, regenerate the certificate and rebuild the package.

---

## Project structure

```text
purble-place-W10M/
├── tools/
│   ├── pple-res/
│   │   ├── src/
│   │   └── uwp/
│   └── third_party/
│       ├── SDL2-uwp-arm/
│       ├── SDL2_image-uwp-arm/
│       └── SDL2_ttf-uwp-arm/
├── Purble Place/       # Local original game resources
├── build/              # Generated build files and packages
└── README.md
```

The `build/` directory contains generated files and is not required in the repository.

---

## Credits and acknowledgements

This project builds upon the work of several developers and open-source projects. Their contributions made this Windows 10 Mobile port possible.

### Original reconstruction

- **[Areshkew — Purble Place Decompilation](https://github.com/Areshkew/purble-place-decomp)** — Original C++ reconstruction of Purble Place, including resource analysis, game logic, rendering and underlying systems. This Windows 10 Mobile fork builds upon that work and adapts it for UWP ARM32.

### Libraries and dependencies

- **[SDL](https://www.libsdl.org/)** — Sam Lantinga and the SDL contributors. Multimedia and platform abstraction.
- **[SDL_image](https://github.com/libsdl-org/SDL_image)** — Sam Lantinga and its contributors. Image-loading functionality.
- **[SDL_ttf](https://github.com/libsdl-org/SDL_ttf)** — Sam Lantinga and its contributors. TrueType font rendering.
- **[FreeType](https://freetype.org/)** — The FreeType Project contributors, for font-rendering technology where applicable.
- **[Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans)** — Google and the Noto project contributors. Font used by the application.

### Original game

- **Microsoft Purble Place** — The original game, artwork, sounds and game resources belong to their respective copyright holders.

### Licensing and third-party notices

The SDL libraries and their bundled dependencies retain their respective licenses and copyright notices.

Please refer to the license and notice files included with each dependency for the applicable terms.

The original game files are not distributed with this repository.

---

## Disclaimer

This is an independent experimental community project.

It is not affiliated with, endorsed by, or sponsored by Microsoft or the original authors of Purble Place.

All trademarks, original game assets and third-party components remain the property of their respective owners.

**The code in this repository does not automatically grant permission to redistribute proprietary Purble Place game files or third-party assets.**