# Purble Place Reconstruction — Windows Phone 8.1

A port of the [Purble Place reconstruction](https://github.com/Areshkew/purble-place-decomp) to Windows Phone 8.1 (ARM). It includes the main menu and the three games: Purble Pairs, Comfy Cakes and Purble Shop.

> **Status: experimental.** It installs, starts and plays on a real Windows Phone 8.1 device. Some animation, graphics and sound bugs remain.

![Main menu](docs/screenshots/menu.png)

The original game files are **not included**. You need your own copy of Purble Place.

## Building

You build on a Windows 10 or 11 PC (64-bit). You do **not** need the Windows Phone 8.1 SDK.

### 1. Install the tools

- **Visual Studio 2017** (Community is enough) with *Desktop development with C++*, *Universal Windows Platform development* and the **VC++ 2017 v141 ARM** build tools.
- **Windows 10 SDK 10.0.15063** and **10.0.19041**, from the Visual Studio installer or Microsoft's SDK archive.
- **CMake** 3.20 or later and **Ninja**, both on `PATH`.

### 2. Add the game files

Copy these from your Purble Place installation into a folder named `Purble Place` at the root of this repository:

```text
Purble Place/
├── PurblePlace.dll
├── PurblePlace2.dll
├── CardGames.dll
└── en-US/
    └── PurblePlace.exe.mui
```

Git ignores this folder. Do not commit or redistribute its contents, nor packages that contain them.

### 3. Build

In PowerShell, at the root of the repository:

```powershell
.\build-wp81-arm.ps1 -Version "1.2.0.6"
```

If Windows blocks the script, run `Set-ExecutionPolicy -Scope Process Bypass` first.

The first run also downloads the SDL2 sources from libsdl.org and converts the game's sounds to WAV; later runs only rebuild what changed. The package is written to:

```text
build\wp81\package\PurblePlaceWP81_1.2.0.6_arm.appx
```

Raise the version each time you want to update an installed copy.

## Installing on the phone

Windows Phone 8.1 refuses self-signed packages, so this one is unsigned and needs an **interop-unlocked** phone with [CMD Injector WP8](https://github.com/fadilfadz01/CMD.Injector_WP8):

1. Copy the `.appx` to the phone.
2. In CMD Injector, open **PacMan** and choose the file with **Browse**.
3. Leave **Deployment option** on **Deployment Mode**.
4. Choose **Install** the first time, or **Update** over an older version, and confirm.

## Testing on the PC

The same viewer and SDL2 layer can be built for the PC, which is quicker than trying each change on the phone. From an x64 Visual Studio 2017 developer prompt, after the first phone build:

```bat
cmake -S tools/pple-res -B build/pc -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_STANDARD=17 -DPPLE_BUILD_HOST_VIEW=ON -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/pc
ctest --test-dir build/pc

build\pc\pple-view.exe "Purble Place\PurblePlace.dll" "Purble Place\PurblePlace2.dll" "Purble Place\CardGames.dll" --menu --mui "Purble Place\en-US\PurblePlace.exe.mui" --audio-dir build\audio --font fonts\NotoSans-Regular.ttf --width 800 --height 480
```

## Known issues

- Some sprites and animations still differ from the original, mostly in Comfy Cakes.
- Some sound effects may be missing or inconsistent.
- Phones with 512 MB of memory are untested.

Bug reports are welcome: say which phone, which game and what you did. If touches land in the wrong place, build with `-TouchTest` and attach a screenshot.

## AI Usage & Disclosure

This project uses Artificial Intelligence (AI) tools as part of its development process. AI-assisted tools may be used for programming, debugging, code review, documentation, research and development support.

AI is one of the tools used in this project, alongside human development, testing and decision-making.

**If you are uncomfortable with the use of AI in this project, please feel free not to use it.**

By using this project, you acknowledge that AI-assisted tools may have contributed to parts of its development.

## Project structure

```text
├── build-wp81-arm.ps1   # The whole build: SDL, sounds, app and package
├── tools/
│   ├── fetch-sdl.ps1    # Downloads the SDL2 sources
│   ├── wp81/            # Phone build and packaging (how it works: tools/wp81/README.md)
│   ├── sdl2-static/     # SDL2_image, SDL2_ttf and their libraries
│   ├── pple-res/        # The game: resource reading, rules and viewer
│   └── third_party/     # Downloaded sources; not tracked
├── fonts/
├── docs/screenshots/
├── Purble Place/        # Your game files; not tracked
└── build/               # Generated files; not tracked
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
