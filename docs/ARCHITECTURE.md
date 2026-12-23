# Architecture and reverse-engineering plan

## Current pipeline

```text
Local .sfc/.smc -> ROM loader -> cartridge-header inspection
                                  |
                                  +-> CLI / browser metadata report
                                  |
                                  +-> 65C816 linear disassembly
                                  |
                                  +-> reachable-code worklist analysis
                                       branches / calls / unresolved indirect edges
```

The header and mapper selection remain heuristic. The control-flow pass currently
supports standard LoROM file mapping and starts at the reset vector. It does not
yet model bank-register changes, enhancement chips, or all memory-mapped regions.

## 65C816 analysis

- Opcode mnemonics and baseline lengths are table-driven.
- The experimental control-flow analyzer follows conditional branches, BRA/BRL,
  direct JMP/JML and JSR/JSL calls.
- Calls create both a call edge and a continuation edge; direct callees are
  queued for analysis.
- Indirect jumps and returns are represented as unresolved edges.
- Instruction addresses are mapped through the LoROM upper-half bank layout.

### Known correctness gaps

The 65C816 immediate operand length for several instructions depends on the M/X
status flags. This implementation still assumes 8-bit immediates. Consequently,
one incorrectly sized instruction can desynchronize a path. The analyzer also
does not yet seed native/emulation interrupt vectors, infer jump tables, or
distinguish code from data. A direct 24-bit jump is followed, but dynamic bank
switching and cartridge-specific mapping remain out of scope.

## Required stages before native recompilation

1. **Cartridge model:** validate header candidates, board type, enhancement chips,
   ROM bank mapping and SRAM layout.
2. **CPU analysis:** implement processor-state propagation (E, M, X, DBR, PBR),
   interrupt roots, indirect control-flow recovery and code/data confidence.
3. **Per-game reconstruction:** identify game systems and replace PPU, APU, DMA,
   controller and timing dependencies with native host interfaces.
4. **Native host:** define input, audio, video, save-data and frame-pacing APIs.
5. **Validation:** compare deterministic state checkpoints and output against
   reference runs of the original game.

## Native-port reality

SNES machine code is not original source code. A true native port needs
per-game reconstruction of game logic and hardware interactions. A generic
ROM-to-C++ conversion cannot reliably recover the original program.
Commercial ROMs and extracted assets must stay out of the public repository.
