#pragma once

#include "snes/rom_image.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace snes {

enum class FlowEdgeKind {
    Fallthrough,
    ConditionalBranch,
    UnconditionalBranch,
    Call,
    Indirect,
    Return
};

struct ControlFlowEdge {
    std::uint32_t from{};
    std::uint32_t to{};
    FlowEdgeKind kind{FlowEdgeKind::Fallthrough};
    bool resolved{};
};

struct DisassemblyLine {
    std::uint32_t pc{};
    std::uint8_t opcode{};
    std::uint8_t length{};
    std::string mnemonic;
    std::string operand;
    std::vector<std::uint8_t> bytes;
    bool is_control_flow{};
    bool has_static_target{};
    std::uint32_t target{};
};

struct DisassemblyResult {
    std::uint32_t start_pc{};
    std::size_t decoded_bytes{};
    std::vector<DisassemblyLine> instructions;
    std::vector<ControlFlowEdge> edges;
    std::vector<std::string> warnings;
};

// Linear sweep is retained for comparison and quick inspection.
[[nodiscard]] DisassemblyResult disassemble_lorom(
    const RomImage& rom, std::size_t max_instructions = 4096);

// Worklist-based reachable-code analysis for standard LoROM address mapping.
// This is still experimental: interrupt roots, indirect control flow, and
// hardware-specific bank mapping are not yet implemented. The reachable-code
// pass propagates E/M/X state for variable-width immediate operands.
[[nodiscard]] DisassemblyResult analyze_lorom_control_flow(
    const RomImage& rom, std::size_t max_instructions = 20000);

} // namespace snes
