# Architecture and reverse-engineering plan

## Current pipeline

```text
Local .sfc/.smc -> ROM loader -> cartridge-header inspection
                                  |
                                  +-> CLI / browser metadata report
                                  |
                                  +-> preliminary game-profile matching
                                  |
                                  +-> 65C816 linear disassembly
                                  |
                                  +-> reachable-code worklist analysis
                                       branches / calls / unresolved indirect edges
```

The header and mapper selection remain heuristic. The control-flow pass currently
supports standard LoROM file mapping and starts at the reset vector. It does not
yet model bank-register changes, enhancement chips, or all memory-mapped regions.

## Initial ROM profile fingerprints

The repository contains metadata-only fingerprints for the supplied USA ROM
headers. Matching uses ROM size plus internal header fields; it is a candidate
match, not cryptographic proof of an exact dump or revision. ROM bytes and
commercial assets are not stored in the repository.

- Super Mario World (USA): 512 KiB, LoROM, reset vector $8000.
- Super Turrican (USA): 512 KiB, LoROM, reset vector $8040.

## 65C816 analysis

- Opcode mnemonics and baseline lengths are table-driven.
- Reachable-code analysis tracks E/M/X state, including REP, SEP, XCE, CLC, SEC,
  PLP and RTI effects, and uses M/X widths for immediate operands.
- The experimental control-flow analyzer follows conditional branches, BRA/BRL,
  direct JMP/JML and JSR/JSL calls.
- Calls create both a call edge and a continuation edge; direct callees are
  queued for analysis.
- Indirect jumps and returns are represented as unresolved edges.
- Instruction addresses are mapped through the LoROM upper-half bank layout.

### Known correctness gaps

The 65C816 immediate operand length for several instructions depends on M/X.
The reachable-code pass now propagates known E/M/X state from reset and handles
REP, SEP, XCE, CLC, SEC, PLP and RTI conservatively. Unknown widths stop that
path rather than guessing. Call continuations invalidate M/X/C because a callee
may change status. Interrupt roots, jump tables and code/data classification
remain unresolved. A direct 24-bit jump is followed, but dynamic bank
switching and cartridge-specific mapping remain out of scope.

## Experimental native C++ emitter

The experimental code generator emits a guarded straight-line subset into a
standalone C++ function. Supported operations currently include NOP, CLC, SEC,
REP, SEP, immediate LDA/LDX/LDY, AND/ORA/EOR, CMP/CPX/CPY and immediate BIT.
Generated helpers update N/Z and compare carry semantics for 8- and 16-bit
operands. The instruction width comes from the analyzed instruction length.
Control flow, memory operands, decimal arithmetic, and unsupported opcodes are
still rejected. The CLI option `--emit-cpp` attempts to emit only the contiguous
supported prefix beginning at the reset vector. This remains a backend
prototype, not a playable native port.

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


## Immediate arithmetic in the native emitter

The experimental emitter now translates immediate ADC and SBC in both 8-bit and
16-bit accumulator widths. Generated native helpers implement carry, overflow,
negative and zero flags, preserve the accumulator high byte in 8-bit mode, and
apply packed-BCD correction when the decimal flag is set. This is still only
instruction-level translation: it does not provide complete CPU execution,
cycle timing, interrupts, or a full machine bus.
