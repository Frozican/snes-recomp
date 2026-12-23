# Roadmap

## Phase 1 — ROM inspection
- [x] Local browser file selection; ROM bytes stay in the browser
- [x] Copier-header detection
- [x] LoROM / HiROM / ExHiROM header candidate scoring
- [x] Basic metadata and reset-vector inspection
- [x] JSON report export
- [x] C++20 CLI inspector and tests
- [ ] Stronger validation against known-good cartridge edge cases

## Phase 2 — 65C816 analysis
- [x] Initial opcode mnemonic and instruction-length tables
- [x] Experimental LoROM linear-sweep disassembler
- [x] Relative branch target calculation
- [x] Worklist-based reachable-code analysis from reset vector
- [x] Conditional branch, direct jump and direct call edges
- [x] Explicit unresolved indirect-jump and return edges
- [ ] Verify all opcode lengths/addressing modes against trusted test vectors
- [x] Track E/M/X status flags and variable-width immediate operands (experimental)
- [ ] Seed native/emulation interrupt-vector entry points
- [ ] Recover indirect jumps and jump tables
- [ ] Mark code/data confidence and overlapping instruction candidates

## Phase 3 — Per-game research
- [x] Add preliminary header-fingerprint profiles for Super Mario World (USA) and Super Turrican (USA)
- [ ] Verify exact ROM revisions with full-file hashes and independent references
- [ ] Build complete per-game control-flow and code/data maps
- [ ] Validate findings with independent traces and documentation
- [ ] Record unsupported hardware behavior explicitly

## Phase 4 — Native reconstruction
- [x] Prototype a guarded straight-line C++ emitter for a small immediate/flag opcode subset
- [x] Add immediate logical, compare and BIT translation with width-aware N/Z/C handling (experimental)
- [x] Add immediate ADC/SBC with binary and packed-BCD flag semantics (experimental)
- [x] Experimental conditional branch, BRA and BRL next-PC emission\n- [ ] Complete memory addressing modes and remaining arithmetic/decimal semantics
- [ ] Expand and verify 65C816 semantics and add basic-block/control-flow code generation
- [ ] Define native rendering/audio/input/memory interfaces
- [ ] Reconstruct game-specific logic and hardware interactions
- [ ] SDL3 host layer
- [ ] Differential behavioral tests

## Phase 5 — Packaging
- [ ] Windows executable
- [ ] Linux packages
- [x] Android NDK / APK packaging for the ROM-inspector preview (not gameplay)
- [ ] Android APK containing a playable native-recompiled game
- [ ] macOS app bundle
- [ ] iOS Xcode project

A phase is not complete merely because it compiles. Reconstructed behavior needs tests.
