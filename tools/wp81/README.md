# How the Windows Phone 8.1 build works

To build and install, see the [main README](../../README.md).

The game is C++17, which the 2013 compiler that targets 8.1 cannot build, and an ordinary Visual
Studio 2017 app needs the Universal CRT and VCLibs 140, which 8.1 does not have. So:

- Everything is compiled by v141 for the phone API family and linked into one executable with the
  **static** C/C++ runtime.
- `implibs/*.def` name every system function the app may import, each from a library or API set that
  8.1 has. Anything else is a link error, not a crash on the phone.
- `wp81_stubs.c` defines the few functions the runtime mentions and the phone lacks (consoles).
- SDL2's C++/CX code uses `vccorlib120_app.dll`. It ships in the package with `msvcr120_app.dll`
  and `msvcp120_app.dll`, taken from Microsoft's VCLibs 120 package.
- `CMakeLists.txt` patches copies of two SDL files: the suspend handler, which would otherwise link
  ConcRT, and the Direct3D 11 renderer, whose clip rectangle is wrong in landscape on a phone.
- `package.ps1` writes the manifest, `resources.pri` and the unsigned package. The game's desktop
  DLLs go in as `.dat` files, because they are only read as data.

## Installation errors seen on 8.1

| Code | Package | Result |
| --- | --- | --- |
| `0x800b0109`, `0x800b010a` | Self-signed | The phone does not trust the certificate. Installing its root did not help. |
| `0x80073cf9` | Unsigned 1.2.0.3 | Gone in 1.2.0.4, which added `resources.pri`, renamed the DLLs and changed the product id. Which one mattered was not tested. |

## Not verified

- Phones with 512 MB of memory. The PC build peaks at 169 MB private on Comfy Cakes (Advanced), the
  heaviest of the five screens measured.
