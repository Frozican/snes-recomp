# SNES Recomp

A browser-based, game-specific SNES reverse-engineering and native-port research toolkit.

> **Status: early development.** The first milestone is ROM inspection and reproducible analysis for legally obtained copies of *Super Mario World* and *Super Turrican*. This project does not yet produce complete native ports.

## Goals

- Load `.sfc` and `.smc` files locally in the browser; ROM bytes are not uploaded.
- Identify copier headers, cartridge mapping, region and internal header fields.
- Build a 65C816 analysis pipeline with bank-aware addressing and control-flow discovery.
- Extract and inspect graphics/audio data structures as research progresses.
- Generate documented, game-specific C++ reconstruction projects.
- Provide platform build targets for Windows, Linux, Android (APK), macOS and iOS.

## Important technical boundary

A generic SNES ROM-to-C++ conversion cannot reliably recover the original source code. A true native port must reconstruct each game's behavior and replace SNES hardware dependencies (CPU timing, PPU, APU, DMA, memory mapping, controllers, etc.) with native implementations. The intended output is a native game, not a SNES emulator bundled at runtime. Unsupported or uncertain behavior must be reported rather than silently represented as a successful port.

## Legal and repository hygiene

Do not commit commercial ROMs, extracted copyrighted assets, or generated game data. Use locally supplied ROMs only where you have the right to do so. The repository contains tooling and original code, not game content.

## Initial milestones

1. ROM container/header inspection.
2. 65C816 disassembly and bank-aware control-flow analysis.
3. Per-game analysis profiles and verification.
4. Native reconstruction modules and SDL-based platform layer.
5. Native packaging: Windows, Linux, Android, macOS and iOS.

## Development

The initial source tree and build instructions will be added in the next milestone.