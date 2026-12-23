# Roadmap

## Phase 1 — ROM inspection
- [x] Local browser file selection and basic header display
- [x] C++ ROM container and internal-header parser
- [ ] Score header candidates using reset vectors, checksum and mapping plausibility
- [ ] Add robust tests for copier headers and malformed files

## Phase 2 — 65C816 analysis
- [ ] Complete opcode table and instruction-length logic
- [ ] Track emulation/native mode and M/X width flags
- [ ] Bank-aware control-flow graph and indirect jump handling
- [ ] Annotate uncertain code/data boundaries

## Phase 3 — Per-game research
- [ ] Super Mario World analysis profile
- [ ] Super Turrican analysis profile
- [ ] Validate discoveries against independent traces and documentation

## Phase 4 — Native reconstruction
- [ ] Define a native rendering/audio/input abstraction
- [ ] Reconstruct game-specific logic and hardware interactions
- [ ] SDL3 host layer
- [ ] Differential tests against reference behavior where lawful test material is available

## Phase 5 — Packaging
- [ ] Windows and Linux builds
- [ ] Android NDK / APK packaging
- [ ] macOS app bundle
- [ ] iOS Xcode project

A milestone is not complete merely because a project compiles. Each reconstructed subsystem needs behavioral tests.
