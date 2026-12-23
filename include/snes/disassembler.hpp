#pragma once

#include "snes/rom_image.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace snes {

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
    std::vector<std::string> warnings;
};

// Initial linear-sweep decoder. Immediate M/X widths are treated as 8-bit
// until processor-state tracking is implemented; results are marked uncertain.
[[nodiscard]] DisassemblyResult disassemble_lorom(
    const RomImage& rom, std::size_t max_instructions = 4096);

} // namespace snes
