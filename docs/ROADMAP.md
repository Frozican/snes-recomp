# Roadmap

## Phase 1 — ROM inspection
- [x] Local browser file selection; ROM bytes stay in the browser
- [x] Copier-header detection
- [x] LoROM / HiROM / ExHiROM header candidate scoring
- [x] Basic metadata, reset-vector and checksum-field inspection
- [x] JSON report export
- [x] C++20 command-line inspector and unit-test target
- [ ] Stronger validation against known-good cartridge databases and edge cases

## Phase 2 — 65C816 analysis
- [x] Initial opcode mnemonic and instruction-length tables
- [x] Experimental LoROM linear-sweep disassembler
- [x] Relative branch target calculation
- [ ] Complete opcode/addressing-mode verification against a trusted test suite
- [ ] Track emulation/native mode and M/X register-width flags
- [ ] Bank-aware control-flow graph
- [ ] Indirect jump/call analysis and uncertainty reporting
- [ ] Distinguish code from embedded data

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

A phase is not complete merely because it compiles. Reconstructed behavior needs tests. A playable native port is a much later milestone than ROM parsing or disassembly.
