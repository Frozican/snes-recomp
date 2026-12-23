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
- [ ] Super Mario World analysis profile
- [ ] Super Turrican analysis profile
- [ ] Validate findings with independent traces and documentation
- [ ] Record unsupported hardware behavior explicitly

## Phase 4 — Native reconstruction
- [ ] Define native rendering/audio/input interfaces
- [ ] Reconstruct game-specific logic and hardware interactions
- [ ] SDL3 host layer
- [ ] Differential behavioral tests

## Phase 5 — Packaging
- [ ] Windows executable
- [ ] Linux packages
- [ ] Android NDK / APK
- [ ] macOS app bundle
- [ ] iOS Xcode project

A phase is not complete merely because it compiles. Reconstructed behavior needs tests.
