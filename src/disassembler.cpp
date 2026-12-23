#include "snes/disassembler.hpp"
#include "snes/header.hpp"

#include <array>
#include <iomanip>
#include <sstream>

namespace snes {
namespace {

constexpr std::array<const char*, 256> names = {
"BRK","ORA","COP","ORA","TSB","ORA","ASL","ORA","PHP","ORA","ASL","PHD","TSB","ORA","ASL","ORA",
"BPL","ORA","ORA","ORA","TRB","ORA","ASL","ORA","CLC","ORA","INC","TCS","TRB","ORA","ASL","ORA",
"JSR","AND","JSL","AND","BIT","AND","ROL","AND","PLP","AND","ROL","PLD","BIT","AND","ROL","AND",
"BMI","AND","AND","AND","BIT","AND","ROL","AND","SEC","AND","DEC","TSC","BIT","AND","ROL","AND",
"RTI","EOR","WDM","EOR","MVP","EOR","LSR","EOR","PHA","EOR","LSR","PHK","JMP","EOR","LSR","EOR",
"BVC","EOR","EOR","EOR","MVN","EOR","LSR","EOR","CLI","EOR","PHY","TCD","JML","EOR","LSR","EOR",
"RTS","ADC","PER","ADC","STZ","ADC","ROR","ADC","PLA","ADC","ROR","RTL","JMP","ADC","ROR","ADC",
"BVS","ADC","ADC","ADC","STZ","ADC","ROR","ADC","SEI","ADC","PLY","TDC","JMP","ADC","ROR","ADC",
"BRA","STA","BRL","STA","STY","STA","STX","STA","DEY","BIT","TXA","PHB","STY","STA","STX","STA",
"BCC","STA","STA","STA","STY","STA","STX","STA","TYA","STA","TXS","TXY","STZ","STA","STZ","STA",
"LDY","LDA","LDX","LDA","LDY","LDA","LDX","LDA","TAY","LDA","TAX","PLB","LDY","LDA","LDX","LDA",
"BCS","LDA","LDA","LDA","LDY","LDA","LDX","LDA","CLV","LDA","TSX","TYX","LDY","LDA","LDX","LDA",
"CPY","CMP","REP","CMP","CPY","CMP","DEC","CMP","INY","CMP","DEX","WAI","CPY","CMP","DEC","CMP",
"BNE","CMP","CMP","CMP","PEI","CMP","DEC","CMP","CLD","CMP","PHX","STP","JML","CMP","DEC","CMP",
"CPX","SBC","SEP","SBC","CPX","SBC","INC","SBC","INX","SBC","NOP","XBA","CPX","SBC","INC","SBC",
"BEQ","SBC","SBC","SBC","PEA","SBC","INC","SBC","SED","SBC","PLX","XCE","JSR","SBC","INC","SBC"
};

// Default byte lengths. 65C816 immediate M/X operands are ambiguous without
// tracking status flags; this table assumes 8-bit immediate operands.
constexpr std::array<std::uint8_t, 256> lengths = {
2,2,2,2,3,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,3,2,2,2,1,3,1,1,3,3,3,4,
3,2,4,2,2,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,3,2,2,2,1,3,1,1,3,3,3,4,
1,2,2,2,3,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,3,2,2,2,1,3,1,1,4,3,3,4,
1,2,3,2,2,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,3,2,2,2,1,3,1,1,3,3,3,4,
2,2,3,2,2,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,2,2,2,2,1,3,1,1,3,3,3,4,
2,2,2,2,2,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,2,2,2,2,1,3,1,1,3,3,3,4,
2,2,2,2,3,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,2,2,2,2,1,3,1,1,4,3,3,4,
2,2,2,2,3,2,2,2,1,2,1,1,3,3,3,4,
2,2,2,2,3,2,2,2,1,3,1,1,3,3,3,4
};

std::string hex(std::uint32_t value, int width) {
    std::ostringstream out;
    out << "$" << std::uppercase << std::hex << std::setw(width)
        << std::setfill('0') << value;
    return out.str();
}

bool branch8(std::uint8_t op) {
    return op == 0x10 || op == 0x30 || op == 0x50 || op == 0x70 ||
           op == 0x90 || op == 0xB0 || op == 0xD0 || op == 0xF0 ||
           op == 0x80;
}
}

DisassemblyResult disassemble_lorom(const RomImage& rom, std::size_t max_instructions) {
    DisassemblyResult result;
    const auto image = rom.bytes();
    const auto header = inspect_header(rom);
    if (header.mapping != Mapping::LoROM) {
        result.warnings.emplace_back("Disassembly currently supports only LoROM mapping candidates.");
        return result;
    }
    const std::size_t header_offset = 0x7FC0;
    if (image.size() < header_offset + 0x40) {
        result.warnings.emplace_back("ROM is too small for a LoROM internal header.");
        return result;
    }
    const std::uint16_t reset = static_cast<std::uint16_t>(
        image[header_offset + 0x3D] | (image[header_offset + 0x3E] << 8));
    if (reset < 0x8000) {
        result.warnings.emplace_back("Reset vector is below $8000; no valid LoROM file mapping was inferred.");
        return result;
    }
    result.start_pc = reset;
    std::size_t offset = static_cast<std::size_t>(reset - 0x8000);
    if (offset >= image.size()) {
        result.warnings.emplace_back("Reset vector points outside the available ROM data.");
        return result;
    }
    result.warnings.emplace_back("Linear sweep only: code/data boundaries and indirect control flow are not resolved.");
    result.warnings.emplace_back("M/X immediate widths assume 8-bit operands; instruction boundaries may be wrong.");
    const std::uint32_t bank = 0x00;
    for (std::size_t count = 0; count < max_instructions && offset < image.size(); ++count) {
        const auto op = image[offset];
        auto len = lengths[op];
        if (offset + len > image.size()) {
            result.warnings.emplace_back("ROM ends in the middle of an instruction.");
            break;
        }
        DisassemblyLine line;
        line.pc = (bank << 16) | (0x8000U + static_cast<std::uint32_t>(offset));
        line.opcode = op;
        line.length = len;
        line.mnemonic = names[op];
        for (std::size_t i = 0; i < len; ++i) line.bytes.push_back(image[offset + i]);
        if (len == 2) line.operand = hex(image[offset + 1], 2);
        if (len == 3) {
            const auto value = static_cast<std::uint16_t>(image[offset + 1] | (image[offset + 2] << 8));
            line.operand = hex(value, 4);
        }
        if (len == 4) {
            const auto value = static_cast<std::uint32_t>(image[offset + 1]) |
                (static_cast<std::uint32_t>(image[offset + 2]) << 8) |
                (static_cast<std::uint32_t>(image[offset + 3]) << 16);
            line.operand = hex(value, 6);
        }
        if (branch8(op)) {
            const auto displacement = static_cast<std::int8_t>(image[offset + 1]);
            line.is_control_flow = true;
            line.has_static_target = true;
            line.target = (line.pc + 2 + displacement) & 0xFFFFFFU;
            line.operand = hex(line.target, 6);
        } else if (op == 0x82) {
            const auto displacement = static_cast<std::int16_t>(image[offset + 1] | (image[offset + 2] << 8));
            line.is_control_flow = true;
            line.has_static_target = true;
            line.target = (line.pc + 3 + displacement) & 0xFFFFFFU;
            line.operand = hex(line.target, 6);
        } else if (op == 0x4C || op == 0x5C || op == 0x20 || op == 0x22 || op == 0x6C || op == 0x7C || op == 0xFC) {
            line.is_control_flow = true;
            if (op == 0x4C || op == 0x5C || op == 0x20 || op == 0x22) {
                line.has_static_target = true;
                line.target = op == 0x22 || op == 0x5C
                    ? static_cast<std::uint32_t>(image[offset + 1]) |
                      (static_cast<std::uint32_t>(image[offset + 2]) << 8) |
                      (static_cast<std::uint32_t>(image[offset + 3]) << 16)
                    : (line.pc & 0xFF0000U) |
                      static_cast<std::uint32_t>(image[offset + 1] | (image[offset + 2] << 8));
            }
        }
        result.instructions.push_back(std::move(line));
        offset += len;
    }
    result.decoded_bytes = offset - static_cast<std::size_t>(reset - 0x8000);
    return result;
}

} // namespace snes
