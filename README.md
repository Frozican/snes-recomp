# SNES Recomp

A browser-based, game-specific SNES reverse-engineering and native-port research toolkit.

**Status: early development.** The current browser prototype inspects local ROM metadata and exports a JSON report. The C++ command-line tool performs the same initial cartridge-header inspection. It does not yet decompile complete games or generate playable native ports.

## Current functionality

- Load `.sfc` and `.smc` files locally in the browser; ROM bytes are not uploaded.
- Detect the common 512-byte copier-header convention.
- Score LoROM, HiROM and ExHiROM internal-header candidates using basic plausibility checks.
- Display title, mapping candidate, region, cartridge fields, reset vector and checksum fields.
- Export a JSON analysis report.
- Build the C++20 inspection tool and run unit tests with CMake.
- GitHub Actions checks C++ builds on Linux, Windows and macOS and validates browser JavaScript syntax.

## Target games

- Super Mario World
- Super Turrican

Game-specific analysis profiles will be added only after the ROM structure and code/data boundaries have been validated. Do not commit ROMs or extracted commercial assets.

## Native-port goal

The intended output is a genuine native application for Windows, Linux, Android (APK), macOS and iOS, not a SNES emulator bundled at runtime. Achieving that requires reconstructing each game's code and replacing its SNES hardware dependencies with native implementations. A generic ROM-to-C++ conversion cannot reliably recover original source code; dynamic code/data boundaries, indirect control flow, timing and hardware registers make this a substantial reverse-engineering task.

## Build the inspector

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/snes-inspect path/to/game.sfc
```

On Windows, the executable is named `snes-inspect.exe` and is placed in the build configuration's output directory.

## Web prototype

Open `web/index.html` in a browser, choose a ROM, inspect the detected metadata and export the JSON report. GitHub Pages deployment is configured through Actions; enable Pages with **GitHub Actions** as the build source in repository settings, then add the repository variable `ENABLE_GITHUB_PAGES=true`.

## Technical plan

See [docs/ROADMAP.md](docs/ROADMAP.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
