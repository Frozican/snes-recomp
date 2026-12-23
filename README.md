# SNES Recomp

A browser-based, game-specific SNES reverse-engineering and native-port research toolkit.

**Status: early development.** The current browser prototype inspects local ROM metadata and exports a JSON report. The C++ command-line tool inspects cartridge headers, recognizes two preliminary game-profile fingerprints, and provides experimental 65C816 disassembly and reachable-code analysis. It does not yet generate playable native ports.

## Current functionality

- Load `.sfc` and `.smc` files locally in the browser; ROM bytes are not uploaded.
- Detect the common 512-byte copier-header convention.
- Score LoROM, HiROM and ExHiROM internal-header candidates using basic plausibility checks.
- Display title, mapping, region, cartridge fields, reset vector and checksum fields.
- Match preliminary metadata fingerprints for Super Mario World (USA) and Super Turrican (USA).\n- Experimental C++ emission includes immediate ADC/SBC with binary and packed-BCD arithmetic, status-flag updates, and experimental conditional/unconditional branch next-PC emission.
- Export a JSON analysis report.
- Build the C++20 inspection tool and run unit tests with CMake.
- GitHub Actions checks C++ builds on Linux, Windows and macOS and validates browser JavaScript syntax.

## Target games

- Super Mario World (USA)
- Super Turrican (USA)

The initial profile match uses ROM size and internal header fields. It is not a cryptographic identity check and does not prove an exact dump revision. ROMs and extracted commercial assets must not be committed.

## Native-port goal

The intended output is a genuine native application for Windows, Linux, Android (APK), macOS and iOS, not a SNES emulator bundled at runtime. Achieving that requires reconstructing each game's code and replacing its SNES hardware dependencies with native implementations. A generic ROM-to-C++ conversion cannot reliably recover original source code; dynamic code/data boundaries, indirect control flow, timing and hardware registers make this a substantial reverse-engineering task.

## Android APK preview\n\nThe **Android APK preview** workflow builds an installable APK. Download `snes-recomp-android-inspector-preview` from the workflow run's Artifacts section. It uses the C++ core through JNI and inspects a locally selected `.sfc` / `.smc` file. **It is not a playable game port**: native 65C816 reconstruction and SNES graphics/audio/input hardware are not implemented yet.\n\n## Build the inspector

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/snes-inspect path/to/game.sfc --profile
```

On Windows, the executable is named `snes-inspect.exe` and is placed in the build configuration's output directory.

## Try the current prototype

Every successful GitHub Actions run publishes downloadable test builds:

1. Open [Actions](https://github.com/Frozican/snes-recomp/actions).
2. Select the newest **Build and test** run on `main`.
3. Download `snes-inspect-windows`, `snes-inspect-Linux`, or `snes-inspect-macOS` under **Artifacts**.
4. Download `snes-recomp-web-preview` to try the browser inspector locally.

The browser prototype opens `web/index.html`, reads the selected ROM locally, displays the cartridge-header candidates and exports a JSON report. It does not upload the ROM.

For the native C++ inspector, run:

```sh
# Header inspection and preliminary game-profile matching
./snes-inspect path/to/game.sfc --profile

# Experimental linear disassembly
./snes-inspect path/to/game.sfc --disassemble

# Experimental reachable-code analysis
./snes-inspect path/to/game.sfc --cfg
```

On Windows use `snes-inspect.exe`. The CFG output is experimental: it currently targets standard LoROM and may miss code reached through indirect jumps, interrupt vectors or hardware-specific bank switching.

GitHub Pages deployment can also be enabled by selecting **GitHub Actions** as the Pages build source in repository settings and adding the repository variable `ENABLE_GITHUB_PAGES=true`.

## Technical plan

See [docs/ROADMAP.md](docs/ROADMAP.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
