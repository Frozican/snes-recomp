#include "snes/disassembler.hpp"
#include "snes/header.hpp"

#include <array>
#include <iomanip>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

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

bool conditional_branch(std::uint8_t op) {
    return op == 0x10 || op == 0x30 || op == 0x50 || op == 0x70 ||
           op == 0x90 || op == 0xB0 || op == 0xD0 || op == 0xF0;
}
bool terminal_return(std::uint8_t op) {
    return op == 0x40 || op == 0x60 || op == 0x6B || op == 0xDB || op == 0xCB;
}
bool indirect_jump(std::uint8_t op) {
    return op == 0x6C || op == 0x7C || op == 0xDC || op == 0xFC;
}

bool lorom_offset(std::uint32_t pc, std::size_t image_size, std::size_t& offset) {
    const auto bank = static_cast<std::uint8_t>((pc >> 16) & 0xFFU);
    const auto address = static_cast<std::uint16_t>(pc & 0xFFFFU);
    if (address < 0x8000U || bank == 0x7EU || bank == 0x7FU) return false;
    const std::size_t physical_bank = static_cast<std::size_t>(bank & 0x7FU);
    offset = physical_bank * 0x8000U + static_cast<std::size_t>(address & 0x7FFFU);
    return offset < image_size;
}

std::uint32_t next_pc(std::uint32_t pc, std::uint8_t length) {
    const auto bank = pc & 0xFF0000U;
    const auto address = static_cast<std::uint16_t>(pc + length);
    return bank | address;
}

DisassemblyLine decode(std::span<const std::uint8_t> image, std::size_t offset, std::uint32_t pc, std::uint8_t forced_length = 0) {
    const auto op = image[offset];
    const auto len = forced_length == 0 ? lengths[op] : forced_length;
    DisassemblyLine line;
    line.pc = pc;
    line.opcode = op;
    line.length = len;
    line.mnemonic = names[op];
    for (std::size_t i = 0; i < len; ++i) line.bytes.push_back(image[offset + i]);
    if (len == 2) line.operand = hex(image[offset + 1], 2);
    if (len == 3) {
        const auto value = static_cast<std::uint16_t>(image[offset + 1] |
            (static_cast<std::uint16_t>(image[offset + 2]) << 8U));
        line.operand = hex(value, 4);
    }
    if (len == 4) {
        const auto value = static_cast<std::uint32_t>(image[offset + 1]) |
            (static_cast<std::uint32_t>(image[offset + 2]) << 8U) |
            (static_cast<std::uint32_t>(image[offset + 3]) << 16U);
        line.operand = hex(value, 6);
    }
    return line;
}

std::uint32_t branch_target(std::uint32_t pc, std::int32_t displacement, std::uint8_t len) {
    return (pc & 0xFF0000U) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(pc) + len + displacement);
}

std::uint32_t vector_target(std::uint32_t pc, std::uint16_t address) {
    return (pc & 0xFF0000U) | address;
}

} // namespace

DisassemblyResult disassemble_lorom(const RomImage& rom, std::size_t max_instructions) {
    DisassemblyResult result;
    const auto image = rom.bytes();
    const auto header = inspect_header(rom);
    if (header.mapping != Mapping::LoROM) {
        result.warnings.emplace_back("Disassembly currently supports only LoROM mapping candidates.");
        return result;
    }
    const auto reset = header.reset_vector;
    if (reset < 0x8000U) {
        result.warnings.emplace_back("Reset vector is below $8000; no valid LoROM file mapping was inferred.");
        return result;
    }
    result.start_pc = reset;
    std::size_t offset{};
    if (!lorom_offset(result.start_pc, image.size(), offset)) {
        result.warnings.emplace_back("Reset vector points outside the available ROM data.");
        return result;
    }
    result.warnings.emplace_back("Linear sweep only: code/data boundaries and indirect control flow are not resolved.");
    result.warnings.emplace_back("M/X immediate widths assume 8-bit operands; instruction boundaries may be wrong.");
    for (std::size_t count = 0; count < max_instructions && offset < image.size(); ++count) {
        const auto len = lengths[image[offset]];
        if (offset + len > image.size()) {
            result.warnings.emplace_back("ROM ends in the middle of an instruction.");
            break;
        }
        auto line = decode(image, offset, 0x008000U + static_cast<std::uint32_t>(offset));
        if (conditional_branch(line.opcode) || line.opcode == 0x80) {
            line.is_control_flow = true;
            line.has_static_target = true;
            line.target = branch_target(line.pc, static_cast<std::int8_t>(image[offset + 1]), 2);
            line.operand = hex(line.target, 6);
        } else if (line.opcode == 0x82) {
            line.is_control_flow = true;
            const auto displacement = static_cast<std::int16_t>(image[offset + 1] |
                (static_cast<std::uint16_t>(image[offset + 2]) << 8U));
            line.has_static_target = true;
            line.target = branch_target(line.pc, displacement, 3);
            line.operand = hex(line.target, 6);
        }
        result.instructions.push_back(std::move(line));
        offset += len;
    }
    result.decoded_bytes = offset;
    return result;
}

DisassemblyResult analyze_lorom_control_flow(const RomImage& rom, std::size_t max_instructions) {
    DisassemblyResult result;
    const auto image = rom.bytes();
    const auto header = inspect_header(rom);
    if (header.mapping != Mapping::LoROM) {
        result.warnings.emplace_back("Control-flow analysis currently supports only LoROM mapping candidates.");
        return result;
    }
    if (header.reset_vector < 0x8000U) {
        result.warnings.emplace_back("Reset vector is below $8000; cannot establish a LoROM entry point.");
        return result;
    }
    struct CpuState { std::int8_t e{1}, m{1}, x{1}, c{-1}; };
    struct Work { std::uint32_t pc; CpuState s; };
    using Key = std::tuple<std::uint32_t,std::int8_t,std::int8_t,std::int8_t,std::int8_t>;
    auto key = [](std::uint32_t pc, const CpuState& s) { return Key{pc,s.e,s.m,s.x,s.c}; };
    auto normalize = [](CpuState& s) { if (s.e == 1) s.m = s.x = 1; };
    auto length_for = [](std::uint8_t op, const CpuState& s) -> std::uint8_t {
        const bool m = op==0x09||op==0x29||op==0x49||op==0x69||op==0x89||op==0xA9||op==0xC9||op==0xE9;
        const bool x = op==0xA0||op==0xA2||op==0xC0||op==0xE0;
        if (m) return s.m<0 ? 0 : (s.m==0 ? 3 : 2);
        if (x) return s.x<0 ? 0 : (s.x==0 ? 3 : 2);
        return lengths[op];
    };
    result.start_pc = header.reset_vector;
    result.warnings.emplace_back("Reachability analysis tracks E/M/X and variable-width immediate operands from the reset vector.");
    result.warnings.emplace_back("Call continuations conservatively invalidate M/X/C because callees may change processor status.");
    result.warnings.emplace_back("Indirect jumps, jump tables, interrupt vectors and hardware bank changes remain unresolved.");
    std::queue<Work> pending;
    std::set<Key> visited;
    std::map<std::uint32_t,DisassemblyLine> decoded;
    std::map<std::uint32_t,std::uint8_t> decoded_lengths;
    CpuState initial{};
    pending.push({result.start_pc,initial}); visited.insert(key(result.start_pc,initial));
    auto enqueue = [&](std::uint32_t pc, CpuState s) {
        normalize(s);
        std::size_t off{};
        if (!lorom_offset(pc,image.size(),off)) {
            result.warnings.emplace_back("Skipped out-of-range or non-ROM control-flow target "+hex(pc,6)+".");
            return;
        }
        if (visited.insert(key(pc,s)).second) pending.push({pc,s});
    };
    while (!pending.empty() && decoded.size()<max_instructions) {
        auto work=pending.front(); pending.pop();
        auto pc=work.pc; auto state=work.s;
        while (decoded.size()<max_instructions) {
            std::size_t off{};
            if (!lorom_offset(pc,image.size(),off)) break;
            const auto op=image[off], len=length_for(op,state);
            if (!len) {
                result.warnings.emplace_back("Ambiguous M/X width at "+hex(pc,6)+"; stopped this path instead of guessing.");
                break;
            }
            if (off+len>image.size()) {
                result.warnings.emplace_back("ROM ends in the middle of an instruction at "+hex(pc,6)+".");
                break;
            }
            auto line=decode(image,off,pc,len);
            const auto fall=next_pc(pc,len);
            auto after=state;
            if (op==0xC2 || op==0xE2) {
                const auto mask=image[off+1]; const std::int8_t v=op==0xE2?1:0;
                if (mask&0x20U) after.m=v;
                if (mask&0x10U) after.x=v;
                normalize(after);
            } else if (op==0x18) after.c=0;
            else if (op==0x38) after.c=1;
            else if (op==0xFB) { const auto e=after.e; after.e=after.c; after.c=e; if (after.e<0) { if (after.m!=1) after.m=-1; if (after.x!=1) after.x=-1; } normalize(after); }
            else if (op==0x28 || op==0x40) { after.m=after.x=after.c=-1; normalize(after); }

            bool continue_block=true;
            if (conditional_branch(op)) {
                const auto target=branch_target(pc,static_cast<std::int8_t>(image[off+1]),2);
                line.is_control_flow=line.has_static_target=true; line.target=target; line.operand=hex(target,6);
                result.edges.push_back({pc,target,FlowEdgeKind::ConditionalBranch,true});
                result.edges.push_back({pc,fall,FlowEdgeKind::Fallthrough,true});
                enqueue(target,after); enqueue(fall,after); continue_block=false;
            } else if (op==0x80 || op==0x82) {
                std::int32_t d=op==0x80?static_cast<std::int8_t>(image[off+1]):static_cast<std::int16_t>(image[off+1]|(static_cast<std::uint16_t>(image[off+2])<<8U));
                const auto target=branch_target(pc,d,len);
                line.is_control_flow=line.has_static_target=true; line.target=target; line.operand=hex(target,6);
                result.edges.push_back({pc,target,FlowEdgeKind::UnconditionalBranch,true}); enqueue(target,after); continue_block=false;
            } else if (op==0x4C || op==0x5C) {
                const auto target=op==0x5C ? static_cast<std::uint32_t>(image[off+1])|(static_cast<std::uint32_t>(image[off+2])<<8U)|(static_cast<std::uint32_t>(image[off+3])<<16U)
                    : vector_target(pc,static_cast<std::uint16_t>(image[off+1]|(static_cast<std::uint16_t>(image[off+2])<<8U)));
                line.is_control_flow=line.has_static_target=true; line.target=target; line.operand=hex(target,6);
                result.edges.push_back({pc,target,FlowEdgeKind::UnconditionalBranch,true}); enqueue(target,after); continue_block=false;
            } else if (op==0x20 || op==0x22) {
                const auto target=op==0x22 ? static_cast<std::uint32_t>(image[off+1])|(static_cast<std::uint32_t>(image[off+2])<<8U)|(static_cast<std::uint32_t>(image[off+3])<<16U)
                    : vector_target(pc,static_cast<std::uint16_t>(image[off+1]|(static_cast<std::uint16_t>(image[off+2])<<8U)));
                line.is_control_flow=line.has_static_target=true; line.target=target; line.operand=hex(target,6);
                result.edges.push_back({pc,target,FlowEdgeKind::Call,true}); result.edges.push_back({pc,fall,FlowEdgeKind::Fallthrough,true});
                enqueue(target,state); after.m=after.x=after.c=-1; normalize(after); enqueue(fall,after);
                decoded.emplace(pc,std::move(line)); decoded_lengths[pc]=len; continue_block=false;
            } else if (indirect_jump(op)) {
                line.is_control_flow=true; result.edges.push_back({pc,0,FlowEdgeKind::Indirect,false}); continue_block=false;
            } else if (terminal_return(op)||op==0x00||op==0x02) {
                line.is_control_flow=true; result.edges.push_back({pc,0,FlowEdgeKind::Return,false}); continue_block=false;
            }
            auto old=decoded_lengths.find(pc);
            if (old!=decoded_lengths.end() && old->second!=len) {
                result.warnings.emplace_back("Overlapping decode with different instruction widths at "+hex(pc,6)+"."); break;
            }
            decoded.emplace(pc,std::move(line)); decoded_lengths[pc]=len;
            if (!continue_block) break;
            pc=fall; state=after;
        }
    }
    if (!pending.empty()) result.warnings.emplace_back("Instruction limit reached; some reachable paths remain unanalyzed.");
    for (auto& [pc,line]:decoded) { (void)pc; result.decoded_bytes+=line.length; result.instructions.push_back(std::move(line)); }
    return result;
}
} // namespace snes
