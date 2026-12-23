# Architecture and reverse-engineering plan

## Current pipeline

```text
Local .sfc/.smc file
        |
        v
ROM image loader ---- strips the optional 512-byte copier header
        |
        v
Cartridge header inspection ---- LoROM / HiROM / ExHiROM candidate
        |
        +---- C++ CLI report
        |
        +---- Browser report (JSON export)
```

The current header selection is heuristic. It is useful for triage, not proof that
a cartridge has been identified correctly. Enhancement chips and unusual board
layouts need explicit support.

## Required stages before native recompilation

1. **Cartridge model**
   - Validate header candidates using mapping, checksum relationships, reset
     vectors, ROM size and board-specific metadata.
   - Identify enhancement hardware (for example Super FX, SA-1, DSP variants).
   - Model ROM banks and address-to-file mappings explicitly.
2. **65C816 analysis**
   - Decode instructions with tracked processor state, especially the M and X
     width flags. Immediate operand lengths depend on those flags.
   - Start from reset and interrupt vectors; follow direct branches and calls.
   - Record unresolved indirect jumps, jump tables and possible code/data
     ambiguities rather than silently treating every byte as code.
3. **Per-game reconstruction**
   - Establish code/data boundaries and identify game-specific engine systems.
   - Reconstruct game logic and replace PPU, APU, DMA, controller and timing
     dependencies with native host interfaces.
   - Keep original copyrighted ROM data out of the public repository.
4. **Native host**
   - Define input, audio, video, save-data and frame-pacing interfaces.
   - Add platform packaging only after a game can run through the host layer.
5. **Validation**
   - Compare deterministic state checkpoints and rendered output against
     reference runs of the original game.
   - Track every unsupported instruction path and hardware interaction.

## Why instruction decoding is stateful

A 65C816 instruction stream cannot safely be split into code and data by
scanning for plausible opcodes. The CPU can execute code in multiple processor
modes, and immediate operands can be 8 or 16 bits depending on M/X. Indirect
control flow also means a linear sweep can miss reachable code or decode data
as instructions. The analyzer must carry CPU state and mark uncertain edges.

## Current limitations

- No 65C816 disassembler or control-flow graph yet.
- No SNES PPU/APU/DMA implementation.
- No game-specific reconstruction for Super Mario World or Super Turrican.
- No native executable or Android APK export yet.
